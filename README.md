# react-native-ota-hot-update

React Native OTA hot update library with full control over your update process. Host bundles on your own server or Git repository. No third-party service required.

[![npm downloads](https://img.shields.io/npm/dw/react-native-ota-hot-update)](https://img.shields.io/npm/dw/react-native-ota-hot-update)
[![npm package](https://img.shields.io/npm/v/react-native-ota-hot-update?color=red)](https://img.shields.io/npm/v/react-native-ota-hot-update?color=red)

### Features

- Full bundle updates from your own server or Git repository
- **Patch updates** — binary diffing (bsdiff) for JS bundles + file-level diffing for assets, **90-98% smaller downloads**
- Rollback to previous versions
- Crash handling with automatic rollback
- Bundle version history management
- SHA-256 integrity verification
- New Architecture (TurboModules) + Old Architecture support
- Expo plugin support

## Table of Contents

- [Installation](#installation)
- [Platform Setup](#platform-setup)
  - [iOS](#ios)
  - [Android](#android)
  - [Expo](#expo)
- [API Reference](#api-reference)
  - [downloadBundleUri](#downloadbundleuri) — Full bundle update
  - [downloadPatchUri](#downloadpatchuri) — Patch update (smaller downloads)
  - [getCurrentVersion](#getcurrentversion)
  - [setCurrentVersion](#setcurrentversion)
  - [resetApp](#resetapp)
  - [removeUpdate](#removeupdate)
  - [rollbackToPreviousBundle](#rollbacktopreviousbundle)
  - [getBundleList](#getbundlelist)
  - [deleteBundleById](#deletebundlebyid)
  - [clearAllBundles](#clearallbundles)
  - [getUpdateMetadata / setUpdateMetadata](#getupdatemetadata--setupdatemetadata)
  - [Git Operations](#git-operations)
- [Patch Update System](#patch-update-system)
  - [How It Works](#how-it-works)
  - [CLI Tool — ota-patch](#cli-tool--ota-patch)
  - [Server Integration](#server-integration-example)
- [Types](#types)
- [License](#license)

---

## Installation

```bash
yarn add react-native-ota-hot-update react-native-blob-util
```

iOS:

```bash
cd ios && pod install
```

## Platform Setup

### iOS

**AppDelegate.m** (RN < 0.77):

```objc
// ADD this import at the top of AppDelegate.m
#import "OtaHotUpdate.h"

- (NSURL *)sourceURLForBridge:(RCTBridge *)bridge {
#if DEBUG
  // KEEP existing debug return
  return [[RCTBundleURLProvider sharedSettings] jsBundleURLForBundleRoot:@"index"];
#else
  // REPLACE release return with this line
  return [OtaHotUpdate getBundle];
#endif
}
```

**AppDelegate.swift** (RN >= 0.77):

```swift
// ADD this import at the top of AppDelegate.swift
import react_native_ota_hot_update

// REPLACE bundleURL() implementation with this block
override func bundleURL() -> URL? {
  #if DEBUG
    // KEEP existing debug bundle URL
    RCTBundleURLProvider.sharedSettings().jsBundleURL(forBundleRoot: "index")
  #else
    // REPLACE release bundle URL with OTA bundle
    OtaHotUpdate.getBundle()
  #endif
}
```

<details>
<summary>Optional: Background download support (iOS)</summary>

**AppDelegate.h:**

```objc
@property (nonatomic, assign) UIBackgroundTaskIdentifier taskIdentifier;
```

**AppDelegate.mm:**

```objc
- (void)applicationWillResignActive:(UIApplication *)application {
   if (self.taskIdentifier != UIBackgroundTaskInvalid) {
      [application endBackgroundTask:self.taskIdentifier];
      self.taskIdentifier = UIBackgroundTaskInvalid;
   }
   __weak AppDelegate *weakSelf = self;
   self.taskIdentifier = [application beginBackgroundTaskWithName:nil expirationHandler:^{
      if (weakSelf) {
          [application endBackgroundTask:weakSelf.taskIdentifier];
          weakSelf.taskIdentifier = UIBackgroundTaskInvalid;
      }
   }];
}
```

**AppDelegate.swift** (RN >= 0.77):

```swift
class AppDelegate: RCTAppDelegate {
  var taskIdentifier: UIBackgroundTaskIdentifier = .invalid

  public override func applicationDidEnterBackground(_ application: UIApplication) {
    if taskIdentifier != .invalid {
      application.endBackgroundTask(taskIdentifier)
      taskIdentifier = .invalid
    }
    taskIdentifier = application.beginBackgroundTask(withName: "OTAUpdate") { [weak self] in
      if let strongSelf = self {
        application.endBackgroundTask(strongSelf.taskIdentifier)
        strongSelf.taskIdentifier = .invalid
      }
    }
  }

  public override func applicationWillEnterForeground(_ application: UIApplication) {
    if taskIdentifier != .invalid {
      application.endBackgroundTask(taskIdentifier)
      taskIdentifier = .invalid
    }
  }
}
```

</details>

### Android

**MainApplication.kt** (RN < 0.82):

```kotlin
// ADD this import in MainApplication.kt
import com.otahotupdate.OtaHotUpdate

// ADD/OVERRIDE getJSBundleFile() inside your ReactNativeHost
override val reactNativeHost: ReactNativeHost =
  object : DefaultReactNativeHost(this) {
    override fun getJSBundleFile(): String? {
      return OtaHotUpdate.bundleJS(this@MainApplication)
    }
  }
```

**MainApplication.kt** (RN >= 0.82):

```kotlin
// SET jsBundleFilePath to OTA bundle path in getDefaultReactHost(...)
override val reactHost: ReactHost by lazy {
  getDefaultReactHost(
    context = applicationContext,
    packageList = PackageList(this).packages.apply { },
    jsBundleFilePath = OtaHotUpdate.bundleJS(applicationContext)
  )
}
```

**AndroidManifest.xml:**

```xml
<!-- ADD this permission near other <uses-permission> entries -->
<uses-permission android:name="android.permission.READ_EXTERNAL_STORAGE" />
<!-- ADD this attribute in the <application ...> tag -->
<application android:requestLegacyExternalStorage="true" ... >
```

To disable crash-rollback, pass `false`:

```kotlin
OtaHotUpdate.bundleJS(this@MainApplication, false)
```

### Expo

**app.json:**

Add the plugin entry in the `plugins` array.

```json
{
  "plugins": ["react-native-ota-hot-update"]
}
```

---

## API Reference

```ts
import hotUpdate from 'react-native-ota-hot-update';
```

### `downloadBundleUri`

Download and install a full bundle update from a URL.

```ts
hotUpdate.downloadBundleUri(
  downloadManager: DownloadManager,
  uri: string,
  version?: number,
  sha256?: string,
  option?: UpdateOption
): Promise<void>
```

| Parameter         | Type              | Description                                                |
| ----------------- | ----------------- | ---------------------------------------------------------- |
| `downloadManager` | `DownloadManager` | Download manager instance (e.g. `ReactNativeBlobUtil`)     |
| `uri`             | `string`          | URL to the bundle zip file                                 |
| `version`         | `number`          | Version number (must be > current version)                 |
| `sha256`          | `string`          | Optional SHA-256 hash for integrity verification           |
| `option`          | `UpdateOption`    | Optional configuration (see [UpdateOption](#updateoption)) |

**Example:**

```ts
import hotUpdate from 'react-native-ota-hot-update';
import ReactNativeBlobUtil from 'react-native-blob-util';

hotUpdate.downloadBundleUri(ReactNativeBlobUtil, bundleUrl, 5, undefined, {
  updateSuccess: () => console.log('Update installed!'),
  updateFail: (msg) => console.error('Update failed:', msg),
  progress: (received, total) => {
    console.log(`${((+received / +total) * 100).toFixed(0)}%`);
  },
  restartAfterInstall: true,
  maxBundleVersions: 3,
});
```

---

### `downloadPatchUri`

Download and apply a **patch update** to the current bundle. Uses binary diffing (bsdiff) for JS bundles and file-level diffing for assets, resulting in **90-98% smaller downloads** compared to full bundle updates.

```ts
hotUpdate.downloadPatchUri(
  downloadManager: DownloadManager,
  uri: string,
  version?: number,
  sha256?: string,
  option?: PatchUpdateOption
): Promise<void>
```

| Parameter         | Type                | Description                                                          |
| ----------------- | ------------------- | -------------------------------------------------------------------- |
| `downloadManager` | `DownloadManager`   | Download manager instance (e.g. `ReactNativeBlobUtil`)               |
| `uri`             | `string`            | URL to the patch zip file                                            |
| `version`         | `number`            | Version number (must be > current version)                           |
| `sha256`          | `string`            | Optional SHA-256 hash for integrity verification                     |
| `option`          | `PatchUpdateOption` | Optional configuration (see [PatchUpdateOption](#patchupdateoption)) |

**Example:**

```ts
hotUpdate.downloadPatchUri(ReactNativeBlobUtil, patchUrl, 6, undefined, {
  updateSuccess: () => console.log('Patch applied!'),
  updateFail: (msg) => console.error('Patch failed:', msg),
  progress: (received, total) => {
    console.log(`${((+received / +total) * 100).toFixed(0)}%`);
  },
  restartAfterInstall: true,
});
```

> Patch updates require a current bundle to be installed. The patch is applied against the currently active bundle.

---

### `getCurrentVersion`

Returns the current installed bundle version as a number.

```ts
const version: number = await hotUpdate.getCurrentVersion();
```

---

### `setCurrentVersion`

Manually set the current version number.

```ts
await hotUpdate.setCurrentVersion(5);
```

---

### `resetApp`

Restart the app to apply a newly installed bundle.

```ts
hotUpdate.resetApp();
```

---

### `removeUpdate`

Remove the current update and optionally restart to revert to the built-in bundle.

```ts
hotUpdate.removeUpdate(true); // pass true to restart after removing
```

---

### `rollbackToPreviousBundle`

Roll back to the previous bundle version from history.

```ts
const success: boolean = await hotUpdate.rollbackToPreviousBundle();
if (success) {
  hotUpdate.resetApp();
}
```

---

### `getBundleList`

Get all stored bundle versions.

```ts
const bundles: BundleInfo[] = await hotUpdate.getBundleList();
// [{ id, version, date, path, isActive, metadata }, ...]
```

---

### `deleteBundleById`

Delete a specific bundle by its ID.

```ts
await hotUpdate.deleteBundleById('output_v5_2025_01_25_14_30');
```

---

### `clearAllBundles`

Delete all stored bundles and reset to the built-in bundle.

```ts
await hotUpdate.clearAllBundles();
```

---

### `getUpdateMetadata` / `setUpdateMetadata`

Store and retrieve arbitrary metadata alongside the update.

```ts
await hotUpdate.setUpdateMetadata({ description: 'Bug fix release' });
const meta = await hotUpdate.getUpdateMetadata();
```

---

### Git Operations

```ts
// Check for updates from a Git repo
hotUpdate.git.checkForGitUpdate({
  url: 'https://github.com/user/ota-bundle.git',
  branch: 'main',
  bundlePath: 'output/main.jsbundle',
  onPullSuccess: () => hotUpdate.resetApp(),
  onCloneSuccess: () => hotUpdate.resetApp(),
  onProgress: (received, total) => {
    /* ... */
  },
});

// Remove Git-based update
hotUpdate.git.removeGitUpdate();
```

For full Git documentation, see [DOC_OTA_GIT.md](DOC_OTA_GIT.md).

---

## Patch Update System

### How It Works

Instead of downloading the entire bundle on every update, the patch system computes a **binary diff** between the old and new bundles and sends only the changes:

1. **Build** both old and new bundle zips (as you normally would)
2. **Generate** a patch using the `ota-patch` CLI tool
3. **Host** the patch zip on your server alongside the full bundle
4. **Client** downloads the small patch and applies it locally using native bspatch

|                          | Full Bundle         | Patch Update                |
| ------------------------ | ------------------- | --------------------------- |
| Download size            | 100% (e.g. 5 MB)    | **2-10%** (e.g. 100-500 KB) |
| Requires existing bundle | No                  | Yes                         |
| Method                   | `downloadBundleUri` | `downloadPatchUri`          |

### CLI Tool — `ota-patch`

The CLI tool generates patch diffs between two bundle zip files.

**Install:**

```bash
cd cli && yarn install && yarn build
```

**Usage:**

```bash
npx ota-patch generate \
  --old ./bundles/v5-android.zip \
  --new ./bundles/v6-android.zip \
  --output ./patches/v5-to-v6-android.zip \
  --platform android \
  --base-version 5 \
  --target-version 6
```

| Flag                 | Required | Description                           |
| -------------------- | -------- | ------------------------------------- |
| `--old`              | Yes      | Path to the old (base) bundle zip     |
| `--new`              | Yes      | Path to the new (target) bundle zip   |
| `--output`           | Yes      | Output path for the patch zip         |
| `--platform`         | Yes      | `android` or `ios`                    |
| `--base-version`     | Yes      | Base version number                   |
| `--target-version`   | Yes      | Target version number                 |
| `--bundle-extension` | No       | Bundle file extension (auto-detected) |

**Output example:**

```
=== Patch Generation Complete ===
Old bundle size:  5.2 MB
New bundle size:  5.3 MB
Patch size:       127 KB
Size reduction:   97.6% smaller than full bundle
```

The generated patch zip contains:

- `manifest.json` — file inventory with SHA-256 hashes
- `diffs/` — binary diff files for modified JS bundles
- `files/` — full copies of added/modified asset files

### Server Integration Example

Host both full bundles and patches. Your version API might look like:

```json
{
  "version": 6,
  "downloadAndroidUrl": "https://cdn.example.com/bundles/v6-android.zip",
  "downloadIosUrl": "https://cdn.example.com/bundles/v6-ios.zip",
  "downloadAndroidPatchUrl": "https://cdn.example.com/patches/v5-to-v6-android.zip",
  "downloadIosPatchUrl": "https://cdn.example.com/patches/v5-to-v6-ios.zip",
  "sha256Android": "...",
  "sha256Ios": "..."
}
```

Client-side logic:

```ts
const response = await fetch('https://api.example.com/version');
const update = await response.json();
const currentVersion = await hotUpdate.getCurrentVersion();

if (update.version > currentVersion) {
  const patchUrl =
    Platform.OS === 'ios'
      ? update.downloadIosPatchUrl
      : update.downloadAndroidPatchUrl;

  if (patchUrl) {
    // Try smaller patch update first
    hotUpdate.downloadPatchUri(
      ReactNativeBlobUtil,
      patchUrl,
      update.version,
      sha256,
      {
        restartAfterInstall: true,
        updateFail: () => {
          // Fallback to full bundle if patch fails
          const fullUrl =
            Platform.OS === 'ios'
              ? update.downloadIosUrl
              : update.downloadAndroidUrl;
          hotUpdate.downloadBundleUri(
            ReactNativeBlobUtil,
            fullUrl,
            update.version,
            sha256,
            {
              restartAfterInstall: true,
            }
          );
        },
      }
    );
  } else {
    // No patch available, use full bundle
    const fullUrl =
      Platform.OS === 'ios' ? update.downloadIosUrl : update.downloadAndroidUrl;
    hotUpdate.downloadBundleUri(
      ReactNativeBlobUtil,
      fullUrl,
      update.version,
      undefined,
      {
        restartAfterInstall: true,
      }
    );
  }
}
```

---

## Types

### `UpdateOption`

```ts
interface UpdateOption {
  headers?: Record<string, string>;
  progress?(received: string, total: string): void;
  updateSuccess?(): void;
  updateFail?(message?: string | Error): void;
  restartAfterInstall?: boolean; // default: false
  restartDelay?: number; // default: 300ms
  extensionBundle?: string; // e.g. '.jsbundle'
  metadata?: any;
  maxBundleVersions?: number; // default: 2
}
```

### `PatchUpdateOption`

```ts
interface PatchUpdateOption {
  headers?: Record<string, string>;
  progress?(received: string, total: string): void;
  updateSuccess?(): void;
  updateFail?(message?: string | Error): void;
  restartAfterInstall?: boolean; // default: false
  restartDelay?: number; // default: 300ms
  extensionBundle?: string;
  metadata?: any;
  maxBundleVersions?: number; // default: 2
}
```

### `BundleInfo`

```ts
interface BundleInfo {
  id: string; // e.g. "output_v5_2025_01_25_14_30"
  version: number;
  date: Date;
  path: string;
  isActive: boolean;
  metadata?: any;
}
```

### `UpdateGitOption`

```ts
interface UpdateGitOption {
  url: string;
  bundlePath: string;
  branch?: string;
  folderName?: string;
  onProgress?(received: number, total: number): void;
  onPullSuccess?(): void;
  onPullFailed?(msg: string): void;
  onCloneSuccess?(): void;
  onCloneFailed?(msg: string): void;
  restartAfterInstall?: boolean;
  onFinishProgress?(): void;
}
```

---

> Hot updates only work in **release mode**. Debug mode will not use OTA bundles.

For server-based update guide, see [DOC_OTA_SERVER.md](DOC_OTA_SERVER.md).
For Git-based update guide, see [DOC_OTA_GIT.md](DOC_OTA_GIT.md).
For CMS admin panel guide, see [OTA_CMS.md](OTA_CMS.md).

## License

[MIT](LICENSE)
