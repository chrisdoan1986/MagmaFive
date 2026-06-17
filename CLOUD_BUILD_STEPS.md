# Magma Five: Cloud Build Steps

This version includes a GitHub Actions workflow that builds the Windows VST3 for you.

## Steps

1. Create a new GitHub repository.
2. Upload everything inside this folder to the repository root.
3. Go to the repository's **Actions** tab.
4. Choose **Build Windows VST3**.
5. Click **Run workflow**.
6. When it finishes, download the artifact named **MagmaFive-Windows-VST3**.
7. Unzip it. Inside is `Magma Five.vst3`.
8. Copy the whole `Magma Five.vst3` folder to:

```text
C:\Program Files\Common Files\VST3\
```

9. Rescan plugins in Waveform.

## Notes

- `Magma Five.vst3` is a folder bundle on Windows, not a single DLL.
- Keep the whole folder intact when copying it.
- This is a Katla-inspired original synth, not a Genki product or clone.
