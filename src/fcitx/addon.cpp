#include "fcitx/addon.h"

#include <filesystem>

#include <fcitx/inputcontext.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/statusarea.h>
#include <fcitx/userinterfacemanager.h>

#include "build_config.h"
#include "core/sequential_engine.h"
#include "fcitx/toggle_action.h"

namespace layoutrewrite::fcitxaddon {

namespace {

layoutrewrite::config::EnabledMode parseEnabledMode(const std::string &value) {
    if (value == "Off") {
        return layoutrewrite::config::EnabledMode::Off;
    }
    if (value == "ForceOn") {
        return layoutrewrite::config::EnabledMode::ForceOn;
    }
    return layoutrewrite::config::EnabledMode::Auto;
}

std::filesystem::path sourceProfileDir() { return LAYOUTREWRITE_SOURCE_PROFILE_DIR; }

std::filesystem::path installedProfileDir() { return LAYOUTREWRITE_INSTALL_PROFILE_DIR; }

} // namespace

class LayoutRewriteFactory : public fcitx::AddonFactory {
public:
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        return new LayoutRewrite(manager->instance());
    }
};

LayoutRewrite::LayoutRewrite(fcitx::Instance *instance)
    : instance_(instance),
      factory_([this](fcitx::InputContext &) { return new ContextState(); }),
      toggle_action_(std::make_unique<ToggleAction>(this)) {
    instance_->inputContextManager().registerProperty("layoutRewriteState", &factory_);
    toggle_action_->registerAction("layoutrewrite-toggle", &instance_->userInterfaceManager());

    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextFocusIn, fcitx::EventWatcherPhase::Default,
        [this](fcitx::Event &event) {
            auto &focus_event = static_cast<fcitx::InputContextEvent &>(event);
            ensureStatusAction(focus_event.inputContext());
        }));

    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextKeyEvent, fcitx::EventWatcherPhase::Default,
        [this](fcitx::Event &event) {
            auto &key_event = static_cast<fcitx::KeyEvent &>(event);
            if (key_event.isRelease()) {
                return;
            }
            if (key_event.key().checkKeyList(*config_.toggleKey)) {
                toggleRuntime(key_event.inputContext());
                key_event.filterAndAccept();
            }
        }));

    auto cleanup = [this](fcitx::Event &event, bool replay_pending) {
        auto &ic_event = static_cast<fcitx::InputContextEvent &>(event);
        resetState(ic_event.inputContext(), replay_pending);
    };

    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextFocusOut, fcitx::EventWatcherPhase::Default,
        [this, cleanup](fcitx::Event &event) { cleanup(event, settings_.flush_on_focus_out); }));
    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextReset, fcitx::EventWatcherPhase::Default,
        [cleanup](fcitx::Event &event) { cleanup(event, true); }));
    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextSwitchInputMethod,
        fcitx::EventWatcherPhase::Default, [this, cleanup](fcitx::Event &event) {
            cleanup(event, settings_.flush_on_ime_switch);
        }));

    event_handlers_.emplace_back(instance_->watchEvent(
        fcitx::EventType::InputContextKeyEvent,
        fcitx::EventWatcherPhase::PreInputMethod, [this](fcitx::Event &event) {
            auto &key_event = static_cast<fcitx::KeyEvent &>(event);
            handleKeyEvent(key_event);
        }));

    reloadConfig();
}

LayoutRewrite::~LayoutRewrite() = default;

void LayoutRewrite::reloadConfig() {
    readAsIni(config_, configFile);
    syncSettingsFromConfig();
    reloadProfiles();
}

void LayoutRewrite::setConfig(const fcitx::RawConfig &config) {
    config_.load(config, true);
    safeSaveAsIni(config_, configFile);
    syncSettingsFromConfig();
    reloadProfiles();
}

void LayoutRewrite::toggleRuntime(fcitx::InputContext *input_context) {
    auto *state = stateFor(input_context);
    if (!state) {
        return;
    }
    if (!state->runtime_enabled) {
        state->runtime_enabled = true;
    } else {
        flushAndReplay(input_context, state);
        state->runtime_enabled = false;
        state->clearRewriteState();
    }
    attachStatusAction(input_context);
}

std::string LayoutRewrite::actionShortText(fcitx::InputContext *input_context) const {
    const auto *state = stateFor(input_context);
    if (!state || !state->runtime_enabled) {
        return "LR off";
    }
    if (state->active_profile_id.empty()) {
        return "LR on";
    }
    return "LR " + state->active_profile_id;
}

std::string LayoutRewrite::actionLongText(fcitx::InputContext *input_context) const {
    const auto *state = stateFor(input_context);
    if (!state || !state->runtime_enabled) {
        return "Layout rewrite disabled";
    }
    if (state->active_profile_id.empty()) {
        return "Layout rewrite enabled";
    }
    return "Layout rewrite enabled (" + state->active_profile_id + ")";
}

bool LayoutRewrite::actionChecked(fcitx::InputContext *input_context) const {
    const auto *state = stateFor(input_context);
    return state != nullptr && state->runtime_enabled;
}

void LayoutRewrite::syncSettingsFromConfig() {
    settings_.enabled_mode = parseEnabledMode(*config_.enabledMode);
    settings_.toggle_key = config_.toggleKey->empty() ? "" : config_.toggleKey->front().toString();
    settings_.only_for_japanese_ime = *config_.onlyForJapaneseIME;
    settings_.direct_profile = *config_.directProfile;
    settings_.japanese_profile = *config_.japaneseProfile;
    settings_.allow_ime_unique_names = *config_.allowImeUniqueNames;
    settings_.deny_ime_unique_names = *config_.denyImeUniqueNames;
    settings_.rule_directory = *config_.ruleDirectory;
    settings_.timeout_ms = *config_.timeoutMs;
    settings_.flush_on_focus_out = *config_.flushOnFocusOut;
    settings_.flush_on_ime_switch = *config_.flushOnImeSwitch;
}

void LayoutRewrite::reloadProfiles() {
    repository_.clear();
    repository_.loadDirectory(installedProfileDir());
    if (std::filesystem::exists(sourceProfileDir())) {
        repository_.loadDirectory(sourceProfileDir());
    }
    if (!settings_.rule_directory.empty()) {
        repository_.loadDirectory(settings_.rule_directory);
    }
}

void LayoutRewrite::ensureStatusAction(fcitx::InputContext *input_context) {
    attachStatusAction(input_context);
}

void LayoutRewrite::attachStatusAction(fcitx::InputContext *input_context) {
    input_context->statusArea().removeAction(toggle_action_.get());
    input_context->statusArea().addAction(fcitx::StatusGroup::AfterInputMethod,
                                          toggle_action_.get());
    input_context->updateUserInterface(fcitx::UserInterfaceComponent::StatusArea);
}

profile::ImeInfo LayoutRewrite::currentImeInfo(fcitx::InputContext *input_context) const {
    profile::ImeInfo info;
    if (const auto *entry = instance_->inputMethodEntry(input_context)) {
        info.unique_name = entry->uniqueName();
        info.language_code = entry->languageCode();
        info.is_keyboard = entry->isKeyboard();
    }
    return info;
}

ContextState *LayoutRewrite::stateFor(fcitx::InputContext *input_context) const {
    return input_context->propertyFor(&factory_);
}

bool LayoutRewrite::ensureEngineFor(fcitx::InputContext *input_context,
                                    const profile::ResolvedProfile &resolved) {
    auto *state = stateFor(input_context);
    if (!state) {
        return false;
    }
    if (state->engine && state->active_profile_id == resolved.profile_id) {
        return true;
    }
    const auto profile = repository_.find(resolved.profile_id);
    if (!profile) {
        state->clearRewriteState();
        return false;
    }
    auto effective_profile = *profile;
    effective_profile.timeout_ms = settings_.timeout_ms;
    auto engine = std::make_unique<layoutrewrite::core::SequentialEngine>();
    engine->loadProfile(std::move(effective_profile));
    state->engine = std::move(engine);
    state->active_profile_id = resolved.profile_id;
    return true;
}

void LayoutRewrite::handleKeyEvent(fcitx::KeyEvent &key_event) {
    auto *input_context = key_event.inputContext();
    auto *state = stateFor(input_context);
    if (!state) {
        return;
    }
    if (state->suppress_reentry || key_event.isRelease()) {
        return;
    }

    ensureStatusAction(input_context);

    const auto resolved = resolver_.resolve(settings_, state->runtime_enabled,
                                            currentImeInfo(input_context));
    if (!resolved.enabled) {
        state->clearRewriteState();
        attachStatusAction(input_context);
        return;
    }
    if (!ensureEngineFor(input_context, resolved)) {
        return;
    }

    const auto expired = state->engine->flushExpired(std::chrono::steady_clock::now());
    if (std::holds_alternative<layoutrewrite::core::FlushOnly>(expired) &&
        !std::get<layoutrewrite::core::FlushOnly>(expired).output.empty()) {
        key_event.filter();
        state->suppress_reentry = true;
        replayer_.replay(input_context,
                         std::get<layoutrewrite::core::FlushOnly>(expired).output);
        state->suppress_reentry = false;
    }

    const auto token = tokenizer_.tokenize(key_event);
    if (!token) {
        return;
    }

    const auto decision = state->engine->feed(*token);
    if (std::holds_alternative<layoutrewrite::core::PassThrough>(decision)) {
        return;
    }
    if (std::holds_alternative<layoutrewrite::core::Buffering>(decision)) {
        key_event.filter();
        return;
    }
    if (std::holds_alternative<layoutrewrite::core::FlushAndPass>(decision)) {
        state->suppress_reentry = true;
        replayer_.replay(input_context,
                         std::get<layoutrewrite::core::FlushAndPass>(decision).output);
        state->suppress_reentry = false;
        return;
    }

    key_event.filterAndAccept();
    state->suppress_reentry = true;
    if (std::holds_alternative<layoutrewrite::core::Rewritten>(decision)) {
        replayer_.replay(input_context,
                         std::get<layoutrewrite::core::Rewritten>(decision).output);
    } else if (std::holds_alternative<layoutrewrite::core::FlushOnly>(decision)) {
        replayer_.replay(input_context,
                         std::get<layoutrewrite::core::FlushOnly>(decision).output);
    }
    state->suppress_reentry = false;
}

void LayoutRewrite::flushAndReplay(fcitx::InputContext *input_context,
                                   ContextState *state) {
    if (!state || !state->engine) {
        return;
    }
    const auto flushed = state->engine->flush();
    if (!std::holds_alternative<layoutrewrite::core::FlushOnly>(flushed)) {
        return;
    }
    const auto &output = std::get<layoutrewrite::core::FlushOnly>(flushed).output;
    if (output.empty()) {
        return;
    }
    state->suppress_reentry = true;
    replayer_.replay(input_context, output);
    state->suppress_reentry = false;
}

void LayoutRewrite::resetState(fcitx::InputContext *input_context, bool replay_pending) {
    auto *state = stateFor(input_context);
    if (!state) {
        return;
    }
    if (replay_pending) {
        flushAndReplay(input_context, state);
    }
    state->clearRewriteState();
}

} // namespace layoutrewrite::fcitxaddon

FCITX_ADDON_FACTORY_V2(layoutrewrite, layoutrewrite::fcitxaddon::LayoutRewriteFactory);
