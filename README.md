# Kessel Studio Code

Kessel Studio Code is an independent Android code editor project.

## Current version: 0.1.0

The first milestone is a small native Android application with:
- Create a blank document
- Open text files using Android's Storage Access Framework
- Edit text in a monospaced editor
- Save to an existing document or choose a destination
- Dark Kessel interface

This is the foundation, not yet a full IDE. Syntax highlighting, tabs, project explorer,
terminal, language services, and build integrations are planned for later milestones.

## Build with GitHub Actions

1. Open the **Actions** tab and enable Actions if GitHub asks.
2. Push to `main` or manually run **Android Debug APK**.
3. Download the `kessel-studio-code-debug-apk` artifact from the workflow run.

The workflow builds a debug APK. It does not publish a signed Play Store release.

## Local build

Requires JDK 17, Android SDK (platform 35 and build-tools 35.0.0), and Gradle 8.9.

```bash
gradle assembleDebug
```

APK output:
`app/build/outputs/apk/debug/app-debug.apk`
