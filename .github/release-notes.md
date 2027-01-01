**Menekşe @VERSION@** is an acid bassline synthesizer in the style of the TB-303. Free for everyone and open source.

| System | File | Contains |
| --- | --- | --- |
| macOS 11 or newer, Apple Silicon and Intel | `Menekse-@VERSION@-macOS-universal.zip` | VST3, Audio Unit, standalone app |
| Windows 10 or newer, 64-bit | `Menekse-@VERSION@-Windows-x64.zip` | VST3, standalone app |
| Linux x86-64, glibc 2.35 or newer | `Menekse-@VERSION@-Linux-x64.tar.gz` | VST3, standalone app |

**Install:** unpack the file and follow the `INSTALL.txt` inside. The [user guide](https://github.com/vahaponur/Menekse/blob/main/docs/GUIDE.md) explains how to play it.

**Not signed:** the files have no paid Apple or Microsoft certificate, so your system will warn you the first time. `INSTALL.txt` says what to do.

**Tested:** on every system the files passed Menekşe's own tests and pluginval at its strictest level, on macOS also Apple's `auval`. This version has not been tried by hand in a real DAW, and the Windows and Linux versions have never been opened on a real computer. Please report problems under [Issues](https://github.com/vahaponur/Menekse/issues).

**Verify:** `gh attestation verify <downloaded-file> --repo vahaponur/Menekse` confirms that a file was built from this repository.
