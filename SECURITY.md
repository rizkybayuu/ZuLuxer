# Security & Code Signing Policy (`ZuLuxer`)

## Code Signing Status

> **Note:** SignPath Foundation HSM Authenticode signing is **not yet active** for `ZuLuxer`. Windows release binaries are currently unsigned and accompanied by SHA-256 checksums for integrity verification.

### Scope of Release Artifacts

Official release binaries are built from [`https://github.com/rizkybayuu/ZuLuxer`](https://github.com/rizkybayuu/ZuLuxer) and mirrored at [`https://gitlab.com/rizkybayuu/ZuLuxer`](https://gitlab.com/rizkybayuu/ZuLuxer):

| Platform | Artifact(s) | Signing / Verification Status |
| :--- | :--- | :--- |
| **Windows** (`x86` / `x64`) | `ZuLuxer.exe` + 17 sidecar DLLs (`modules\*.dll`) | Currently unsigned (SignPath Foundation not yet active); verified via `SHA256SUMS.txt` |
| **Linux** (`x86_64`) | `ZuLuxer.AppImage`, `ZuLuxer-v0.1.3-linux-x86_64-64bit.tar.gz` | `SHA256SUMS.txt` (GPG/Sigstore signing when configured in CI) |
| **Android** (`arm64-v8a`, `x86_64`) | `ZuLuxer.apk` (`com.rizkybayuu.zuluxer`) | **APK Signature Scheme v2 + v3** (`v1` JAR signing disabled) — Signer DN: `CN=Rizky Bayuu, OU=ZuCompleluxe, O=ZuCompleluxe, C=ID`, SHA-256 Digest: `2B:00:87:AF:6A:84:59:F2:CE:94:DB:34:8B:87:3E:05:BA:10:B5:E6:AE:AD:B2:CB:5F:A9:57:D3:61:85:41:73` |
| **macOS** (`arm64` / `x86_64`) | `ZuLuxer-v0.1.3-macos-<arch>-64bit.tar.gz` (`ZuLuxer.app`) | Ad-hoc signed (`codesign --sign -`, not Apple Developer ID notarized) + `SHA256SUMS.txt` |
| **iOS** (`arm64`) | `ZuLuxer-v0.1.3-ios-arm64-64bit.ipa` | Unsigned / ad-hoc sideload package + `SHA256SUMS.txt` |

### Build Provenance

- Release artifacts are compiled from public source via automated **GitHub Actions** (`.github/workflows/ci.yml`) and **GitLab CI/CD** (`.gitlab-ci.yml`) pipelines.
- Signing keys, API tokens, and keystores are stored exclusively in protected CI/CD secrets and never committed to the repository.

### Open-Source & Clean-Room Compliance

- **License**: **GNU General Public License v3.0 (GPLv3)** with Section 7 Non-Commercial Runtime Interoperability Exception (see [`LICENSE.md`](LICENSE.md)).
- **No Proprietary Third-Party Assets**: Neither the repository nor any release package contains retail *Zuma Deluxe* executables, *Luxor* `data.mjz` archives, or commercial media assets.
- **No Telemetry / No Credential Harvesting**: Binaries contain zero telemetry, zero advertising SDKs, and do not harvest external credentials.

## Reporting a Vulnerability

Please report security issues, false-positive antivirus reports, or build integrity concerns via **GitLab Confidential Issues** on [`https://gitlab.com/rizkybayuu/ZuLuxer/-/issues`](https://gitlab.com/rizkybayuu/ZuLuxer/-/issues) or **GitHub Security Advisories** on [`https://github.com/rizkybayuu/ZuLuxer/security`](https://github.com/rizkybayuu/ZuLuxer/security).
