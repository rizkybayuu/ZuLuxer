# Security & Code Signing Policy (`ZuLuxer`)

> [!NOTE]
> **Windows Authenticode Status (SignPath Foundation):** **NOT yet active.** Automated [SignPath Foundation](https://signpath.org/) HSM Authenticode signing (powered by [SignPath.io](https://about.signpath.io/)) is planned / pending re-application. Until approved, official Windows `.exe` archives are verified via **SHA-256 (`SHA256SUMS.txt`)** and **GPG2 detached signatures (`.asc`, `KEYS.asc`, fingerprint `6CC86944895CFB3EFF3BE21553A09B141189CCAA`)**.

## Code Signing Policy

### Scope of Signed Artifacts

Official release binaries are built from [`https://github.com/rizkybayuu/ZuLuxer`](https://github.com/rizkybayuu/ZuLuxer) and mirrored at [`https://gitlab.com/rizkybayuu/ZuLuxer`](https://gitlab.com/rizkybayuu/ZuLuxer) across all five supported platforms:

| Platform | Signed Artifact(s) | Signing Authority / Mechanism | Certificate / Verification Details |
| :--- | :--- | :--- | :--- |
| **Windows** (`x86` / `x64`) | `ZuLuxer.exe` + 18 embedded clean-room sidecar DLLs (`modules\*.dll`) | **SHA-256 + GPG2 (`.asc`)** *[Active]*; **SignPath Foundation** HSM Authenticode *[Planned / Pending Re-Application]* | Verify `sha256sum -c SHA256SUMS.txt` and `gpg --verify SHA256SUMS.txt.asc SHA256SUMS.txt` using `KEYS.asc` (`6CC86944895CFB3EFF3BE21553A09B141189CCAA`). |
| **Linux** (`x86_64`) | `ZuLuxer.AppImage`, `ZuLuxer-*-linux-x86_64-64bit.tar.gz`, `SHA256SUMS.txt` | **Sigstore `cosign`** (keyless GitLab CI OIDC `.sigstore.json`) + **GPG2** detached signature (`.asc`) + **SHA-256** | Verified against `https://gitlab.com/rizkybayuu/ZuLuxer` OIDC identity, `SHA256SUMS.txt`, and GPG fingerprint `6CC86944895CFB3EFF3BE21553A09B141189CCAA`. |
| **Android** (`arm64-v8a`, `x86_64`) | `ZuLuxer.apk` (`com.rizkybayuu.zuluxer`) | **APK Signature Scheme v2 + v3** (`v1` JAR signing disabled) | Signer DN: `CN=Rizky Bayuu, OU=ZuCompleluxe, O=ZuCompleluxe, C=ID`<br>SHA-256 Digest: `2B:00:87:AF:6A:84:59:F2:CE:94:DB:34:8B:87:3E:05:BA:10:B5:E6:AE:AD:B2:CB:5F:A9:57:D3:61:85:41:73` |
| **macOS** (`arm64` / `x86_64`) | `ZuLuxer.app` | **Ad-hoc / self-signed (`Entitlements.plist`)** + **SHA-256 / GPG2 (`.asc`)** | Verify via `codesign --verify --deep --strict ZuLuxer.app`, `SHA256SUMS.txt`, and `KEYS.asc`. |
| **iOS & iPadOS** (`arm64`) | `ZuLuxer-*-ios-arm64-64bit.ipa` | **Unsigned sideloadable `.ipa`** + **SHA-256 / GPG2 (`.asc`)** | Signed at install time by AltStore / SideStore / Sideloadly / TrollStore / Xcode. |

### Build Provenance

- Every release binary is compiled exclusively from tagged commits or protected branches on automated **GitLab CI/CD** (`.gitlab-ci.yml`) and **GitHub Actions** pipelines directly from public source in this repository.
- When SignPath Foundation signing is enabled/approved, artifacts are transferred directly from CI build jobs to SignPath HSM without manual local tampering or third-party uploaders.

### Team Roles & Access Control

- **Committer, Reviewer, Approver**: Rizky Bayuu (`@rizkybayuu`)
- Repository signing tokens and release keystores are stored exclusively as **masked & protected CI/CD Variables/Secrets** and never committed to source control.

### Open-Source & Clean-Room Compliance

- **License**: **GNU General Public License v3.0 (GPLv3)** with Section 7 Non-Commercial Runtime Interoperability Exception (see [`LICENSE.md`](LICENSE.md)).
- **No Proprietary Third-Party Binaries**: Neither the repository nor any release contains retail *Zuma Deluxe* or *Luxor* executables, `.pak` archives, `data.mjz` files, audio tracks, or proprietary SDKs.
- **No Credential Harvesting / Telemetry**: Binaries contain zero telemetry, zero advertising SDKs, and do not read external application credentials from Windows Credential Manager or system stores.
- **Privacy Policy**: This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it. Optional network requests (update checks) contact only public release APIs on GitHub and GitLab.
- **Permission Justification (Android)**: `MANAGE_EXTERNAL_STORAGE` is required strictly because the user must select their own external *Zuma Deluxe* folder and *Luxor* `data.mjz` so ZuLuxer can back up `bak/Zuma.exe`, stage sidecar `.dll` modules, and synthesize assets non-destructively. Cleartext HTTP (`usesCleartextTraffic`) is disabled (`false`), `allowBackup` is disabled (`false`), and internal `ZumaRunnerActivity` is `exported="false"`.

## Reporting a Vulnerability

Please report security issues, false-positive AV/SmartScreen/Play Protect reports, or build integrity concerns via:
- **GitLab Confidential Issues**: [`https://gitlab.com/rizkybayuu/ZuLuxer/-/issues`](https://gitlab.com/rizkybayuu/ZuLuxer/-/issues) (`This issue is confidential`)
- **GitHub Security / Issues**: [`https://github.com/rizkybayuu/ZuLuxer/security`](https://github.com/rizkybayuu/ZuLuxer/security)
