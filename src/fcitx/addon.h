#pragma once

#include <memory>
#include <string>
#include <vector>

#include <fcitx-config/configuration.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/event.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/instance.h>

#include "config/settings.h"
#include "fcitx/context_state.h"
#include "fcitx/key_replayer.h"
#include "fcitx/key_tokenizer.h"
#include "profile/profile_repository.h"
#include "profile/profile_resolver.h"

namespace layoutrewrite::fcitxaddon {

FCITX_CONFIGURATION(
    LayoutRewriteConfig,
    fcitx::Option<std::string> enabledMode{this, "EnabledMode", _("Enabled Mode"), "Auto"};
    fcitx::KeyListOption toggleKey{
        this, "ToggleKey", _("Toggle Key"), {fcitx::Key("Control+Alt+Shift+L")},
        fcitx::KeyListConstrain()};
    fcitx::Option<bool> onlyForJapaneseIME{this, "OnlyForJapaneseIME",
                                           _("Enable only for Japanese IME"), true};
    fcitx::Option<std::string> directProfile{this, "DirectProfile", _("Direct profile"),
                                             "direct-basic"};
    fcitx::Option<std::string> japaneseProfile{this, "JapaneseProfile",
                                               _("Japanese profile"), "dvorakjp"};
    fcitx::Option<std::vector<std::string>> allowImeUniqueNames{
        this, "AllowImeUniqueNames", _("Allow IME unique names"), {}};
    fcitx::Option<std::vector<std::string>> denyImeUniqueNames{
        this, "DenyImeUniqueNames", _("Deny IME unique names"), {}};
    fcitx::Option<std::string> ruleDirectory{this, "RuleDirectory", _("Rule directory"), ""};
    fcitx::Option<int> timeoutMs{this, "TimeoutMs", _("Sequential timeout"), 250};
    fcitx::Option<bool> flushOnFocusOut{this, "FlushOnFocusOut", _("Flush on focus out"),
                                        true};
    fcitx::Option<bool> flushOnImeSwitch{this, "FlushOnImeSwitch",
                                         _("Flush on input method switch"), true};);

class ToggleAction;

class LayoutRewrite : public fcitx::AddonInstance {
    static constexpr char configFile[] = "conf/layoutrewrite.conf";

public:
    explicit LayoutRewrite(fcitx::Instance *instance);
    ~LayoutRewrite() override;

    void reloadConfig() override;
    const fcitx::Configuration *getConfig() const override { return &config_; }
    void setConfig(const fcitx::RawConfig &config) override;

    void toggleRuntime(fcitx::InputContext *input_context);
    std::string actionShortText(fcitx::InputContext *input_context) const;
    std::string actionLongText(fcitx::InputContext *input_context) const;
    bool actionChecked(fcitx::InputContext *input_context) const;

private:
    void syncSettingsFromConfig();
    void reloadProfiles();
    void ensureStatusAction(fcitx::InputContext *input_context);
    void attachStatusAction(fcitx::InputContext *input_context);
    profile::ImeInfo currentImeInfo(fcitx::InputContext *input_context) const;
    ContextState *stateFor(fcitx::InputContext *input_context) const;
    bool ensureEngineFor(fcitx::InputContext *input_context,
                         const profile::ResolvedProfile &resolved);
    void handleKeyEvent(fcitx::KeyEvent &key_event);
    void flushAndReplay(fcitx::InputContext *input_context, ContextState *state);
    void resetState(fcitx::InputContext *input_context, bool replay_pending);

    fcitx::Instance *instance_;
    LayoutRewriteConfig config_;
    layoutrewrite::config::Settings settings_;
    KeyTokenizer tokenizer_;
    KeyReplayer replayer_;
    profile::ProfileRepository repository_;
    profile::ProfileResolver resolver_;
    fcitx::FactoryFor<ContextState> factory_;
    std::unique_ptr<ToggleAction> toggle_action_;
    std::vector<std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>> event_handlers_;
};

} // namespace layoutrewrite::fcitxaddon
