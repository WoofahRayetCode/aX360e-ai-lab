# Release signing

AI-lab releases use a dedicated RSA certificate. The private key and
passwords are intentionally not stored in this repository or in session or
command logs.

## Public identity

- Alias: `ax360e-ai-lab`
- Algorithm: RSA 3072 / SHA-256
- Keystore type: PKCS12
- Certificate SHA-256:
  `4C:EA:AC:4D:A0:10:60:E4:ED:AB:00:33:B5:A2:CC:BB:3B:1D:D7:C0:E3:24:7D:BB:63:A0:00:5D:97:59:DB:C9`

Do not trust a release only because its filename looks correct. Verify it with
`apksigner` or `tools/verify_apk.py`, and compare the certificate digest above.

## Local build

Keep the keystore outside the working tree and provide:

- `AX360E_KEYSTORE_FILE`
- `AX360E_KEYSTORE_PASSWORD`
- `AX360E_KEY_ALIAS`
- `AX360E_KEY_PASSWORD`

For PKCS12, `AX360E_KEY_PASSWORD` is the same as
`AX360E_KEYSTORE_PASSWORD`.

Then run:

```sh
./gradlew :app:assembleRelease --no-daemon --console=plain
python3 tools/verify_apk.py \
  --release app/build/outputs/apk/release/app-release.apk
```

## GitHub Actions

The repository secrets are:

- `AX360E_KEYSTORE_BASE64`
- `AX360E_KEYSTORE_PASSWORD`
- `AX360E_KEY_ALIAS`
- `AX360E_KEY_PASSWORD`

Tagged builds decode the keystore into the runner's temporary directory,
build one arm64 APK, verify the package/certificate, calculate SHA-256
checksums, and publish the artifacts to a GitHub prerelease. The keystore is
not uploaded as an artifact.

Losing the private key prevents safe in-place updates under the fork's
application ID. Do not rotate or replace it by merely generating another
keystore; changing the certificate requires a new installation or a new
application ID.
