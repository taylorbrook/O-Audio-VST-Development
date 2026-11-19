---
title: "Licensing & Distribution for Audio Plugins"
created: 2026-03-07
summary: "Industry licensing models (perpetual, subscription, rent-to-own, freemium), distribution channels, installer layout, update checks and pricing for audio plugins. This project ships free under AGPL-3.0 with pay-what-you-want and uses no copy protection, activation or trials; see the licensing hub."
domain: licensing
type: research
keywords:
  - licensing
  - licensing-models
  - distribution
  - plugin-deployment
  - installer
  - update-check
  - pricing
  - agpl
  - pay-what-you-want
stages: [0, 1, 2]
agents: [build, research]
status: current
last_verified: 2026-11-18
juce_version: "8.0.15"
---

# Licensing & Distribution for Audio Plugins

**Complete Reference for Plugin Licensing and Distribution**

**Created:** March 2026
**Version:** 1.0
**Research Depth:** Level 3 (Comprehensive Investigation)

---

## Executive Summary

This document describes how commercial audio plugins are licensed and distributed in the industry: licensing models, sales channels, installers, update checks and pricing.

**This project's position.** Every plugin here ships free under AGPL-3.0 with pay-what-you-want support, so none of the copy protection, activation, iLok or trial schemes described elsewhere in the industry apply; see [lic-agpl-position](agpl-licensing-dependencies.md#lic-agpl-position) and [lic-pwyw](agpl-licensing-dependencies.md#lic-pwyw).

**Key Findings:**
- Perpetual, subscription, rent-to-own and freemium are the common commercial models (Part 1)
- Direct sales, marketplaces and bundles are the common channels; installers must also clear the AU and DAW plugin caches (Part 2)
- An update check runs off the audio and message threads and posts its result to the message thread (section 4)

---

## Table of Contents

### Part 1: Licensing Fundamentals
1. [Licensing Models](#1-licensing-models)

### Part 2: Distribution
2. [Distribution Channels](#2-distribution-channels)
3. [Installer Design](#3-installer-design)
4. [Update Management](#4-update-management)

### Part 3: Business Considerations
5. [Pricing Models](#5-pricing-models)

### Part 4: References
6. [References and Further Reading](#6-references-and-further-reading)

---

## Part 1: Licensing Fundamentals

Industry description only, with prices as of 2026-03 (this doc's research date; not refreshed): the models below are how commercial vendors sell plugins, not this project's path ([lic-pwyw](agpl-licensing-dependencies.md#lic-pwyw)).

## 1. Licensing Models

### 1.1 Perpetual License

The user pays once and owns the license permanently (may or may not include updates).

| Aspect | Details |
|--------|---------|
| Pricing | $29-$499 per plugin (typical indie) |
| Updates | Major versions may require upgrade fee |
| User sentiment | Preferred by most musicians |
| Revenue model | Lumpy; depends on new sales |
| Example | FabFilter, Valhalla DSP |

### 1.2 Subscription

Monthly or annual payments for continued access.

| Aspect | Details |
|--------|---------|
| Pricing | $5-$25/month or $50-$200/year |
| Access | Plugins stop working if subscription lapses |
| User sentiment | Controversial; some resistance |
| Revenue model | Predictable recurring revenue |
| Example | Slate Digital, Plugin Alliance |

### 1.3 Rent-to-Own

Subscription payments that eventually result in ownership.

| Aspect | Details |
|--------|---------|
| Pricing | Fixed monthly payments for N months |
| Ownership | After N payments, license becomes perpetual |
| User sentiment | More accepted than pure subscription |
| Example | Splice, Plugin Alliance |

### 1.4 Freemium / Free with Premium

Base product is free; premium features or presets require payment.

| Aspect | Details |
|--------|---------|
| Strategy | Build user base, convert to paid |
| Free tier | Full functionality, limited presets or output |
| Paid tier | All features, all presets, no watermarking |
| Example | Many indie developers |

---

## Part 2: Distribution

## 2. Distribution Channels

### 2.1 Direct (Own Website)

| Pros | Cons |
|------|------|
| 100% revenue retention | Must handle payments, hosting |
| Own customer relationship | Lower discoverability |
| Full control over pricing | Must handle support |

### 2.2 Plugin Marketplaces

Commission figures as of 2026-03 (this doc's research date); not refreshed.

| Platform | Commission | Audience |
|----------|------------|----------|
| Plugin Boutique | 30-40% | Large audience, curated |
| KVR Marketplace | Free listing | Community-driven |
| Splice | Subscription share | Rent-to-own model |
| Gumroad / Shopify | 5-10% | Simple, indie-friendly |

### 2.3 Bundle Deals

Offering plugin bundles (all plugins for a discounted price) increases average transaction value.

---

## 3. Installer Design

### 3.1 macOS Installer

```bash
# .pkg installer structure
MyPlugin.pkg/
  Distribution
  Resources/
    welcome.html
    license.html
  plugin.pkg/  # Component package
    Payload/
      Library/Audio/Plug-Ins/VST3/MyPlugin.vst3
      Library/Audio/Plug-Ins/Components/MyPlugin.component
    Scripts/
      postinstall  # Clear AU cache
```

### 3.2 Windows Installer (Inno Setup / NSIS)

```
; Inno Setup script excerpt
[Files]
Source: "build\VST3\MyPlugin.vst3\*"; DestDir: "{commoncf}\VST3\MyPlugin.vst3"; Flags: recursesubdirs
Source: "build\AAX\MyPlugin.aaxplugin\*"; DestDir: "{commoncf}\Avid\Audio\Plug-Ins\MyPlugin.aaxplugin"; Flags: recursesubdirs

[Registry]
Root: HKCU; Subkey: "Software\MyCompany\MyPlugin"; ValueType: string; ValueName: "InstallPath"; ValueData: "{app}"
```

### 3.3 Post-Install Steps

After installation, clear plugin caches:

**macOS:**
```bash
killall -9 AudioComponentRegistrar 2>/dev/null || true
rm -rf ~/Library/Caches/AudioUnitCache/
rm -rf ~/Library/Caches/com.apple.audiounits.cache
```

**Windows:**
```powershell
Remove-Item "$env:APPDATA\Ableton\*\PluginScanDb.txt" -Force -ErrorAction SilentlyContinue
```

### 3.4 Code Signing and Notarisation

This project signs and notarises its macOS release builds in CI; the steps live in `.github/workflows/build-and-release.yml` (grep `Codesign Plugins`) and the secrets ladder for a new repository is in memory `pattern_apple_signing_secrets_new_repo_ladder`.

---

## 4. Update Management

### 4.1 Update Notification

```cpp
// Defined by the plugin's UI code; runs on the message thread
void showUpdateNotification(const juce::String& latestVersion, const juce::String& downloadUrl);

class UpdateChecker : public juce::Thread
{
public:
    UpdateChecker() : juce::Thread("UpdateChecker") {}
    ~UpdateChecker() override { stopThread(6000); }

    void run() override
    {
        juce::URL url("https://api.yourcompany.com/check-update?product=MyPlugin&version=" + currentVersion);
        auto stream = url.createInputStream(
            juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                .withConnectionTimeoutMs(5000));

        if (stream != nullptr && ! threadShouldExit())
        {
            auto response = stream->readEntireStreamAsString();
            auto json = juce::JSON::parse(response);

            if (json.isObject())
            {
                juce::String latestVersion = json.getProperty("latest_version", "").toString();
                juce::String downloadUrl = json.getProperty("download_url", "").toString();

                if (latestVersion.isNotEmpty() && latestVersion != currentVersion)
                {
                    // Copy the strings into the lambda: it may run after this thread object is gone
                    juce::MessageManager::callAsync([latestVersion, downloadUrl]
                    {
                        showUpdateNotification(latestVersion, downloadUrl);
                    });
                }
            }
        }
    }

private:
    juce::String currentVersion = JucePlugin_VersionString;
};
```

### 4.2 Semantic Versioning

Follow semantic versioning for plugin updates:
- **Major** (2.0.0): Breaking changes (for example a preset or saved-state format change)
- **Minor** (1.1.0): New features, backward compatible
- **Patch** (1.0.1): Bug fixes only

---

## Part 3: Business Considerations

## 5. Pricing Models

### 5.1 Pricing Strategies

Industry price bands as of 2026-03 (this doc's research date); not refreshed. This project charges nothing and takes pay-what-you-want contributions ([lic-pwyw](agpl-licensing-dependencies.md#lic-pwyw)).

| Strategy | Price Range | Target Market |
|----------|------------|---------------|
| Premium | $149-$499 | Professional studios |
| Mid-range | $49-$149 | Semi-pro, serious hobbyists |
| Budget | $19-$49 | Wide market |
| Introductory | $0-$29 | Market entry, build audience |
| Bundle | 50-70% off individual | Maximize transaction value |

---

## Part 4: References

## 6. References and Further Reading

### Licensing position
- [lic-agpl-position](agpl-licensing-dependencies.md#lic-agpl-position), [lic-pwyw](agpl-licensing-dependencies.md#lic-pwyw) and [lic-juce-licence-tiers](agpl-licensing-dependencies.md#lic-juce-licence-tiers): the project's licence, why it uses no DRM or activation, and why JUCE is taken under AGPLv3

### Technical Resources
- JUCE Documentation: `juce::URL`, `juce::Thread`, `juce::MessageManager::callAsync`

### Business Resources
- KVR Audio: Plugin marketplace and community forum
- Plugin Boutique: Distribution and marketing for plugins
- Audio Developer Conference: Annual conference on plugin development business

### Books
- Russ, M. "Making Money with Music Technology." (Business aspects)
- Audio developer community forums (JUCE forum, KVR developer section)

---

*Research document for all plugins. Covers industry licensing models, distribution channels, installers, update checks and pricing; the project's own licensing position is in the licensing hub.*
