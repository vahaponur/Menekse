**Menekşe @VERSION@** is an acid bassline synthesizer in the style of the TB-303. Free for everyone and open source.

| System | File | Contains |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Menekse-@VERSION@-macOS-installer.pkg` | VST3, Audio Unit, standalone app |
| Windows 10 or newer, 64-bit | `Menekse-@VERSION@-Windows-installer.exe` | VST3, standalone app |
| Linux x86-64, glibc 2.35 or newer | `Menekse-@VERSION@-Linux-x64.tar.gz` | VST3, standalone app |

**Install:** on macOS and Windows, double-click the installer. It puts everything in the right place and replaces an older version. [The steps with every click](https://github.com/vahaponur/Menekse#install). The [user guide](https://github.com/vahaponur/Menekse/blob/main/docs/GUIDE.md) explains how to play it.

**Not signed:** the first time, your system warns you, because the files have no paid Apple or Microsoft certificate. On macOS, click **Done** (not **Move to Trash**), then **Open Anyway** in **System Settings > Privacy & Security**. On Windows, click **More info**, then **Run anyway**.

The `.zip` files are for installing by hand.

**Tested:** on every system the files passed Menekşe's own tests and pluginval at its strictest level, on macOS also Apple's `auval`. This version has not been tried by hand in a real DAW, and the Windows and Linux versions have never been opened on a real computer. Please report problems under [Issues](https://github.com/vahaponur/Menekse/issues).

**Verify:** `gh attestation verify <downloaded-file> --repo vahaponur/Menekse` confirms that a file was built from this repository.
