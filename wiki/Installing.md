# Installing OpenFX

OpenFX is free. Download it only from the [releases page](https://github.com/MaHl111/openfx-for-obs/releases) of this project.

| System | You need | Download |
|--------|----------|----------|
| **Windows** (64-bit) | OBS Studio 31 or newer | `…-windows-x64-installer.exe` (recommended) or `…-windows-x64.zip` |
| **macOS** 12 or newer (Apple silicon and Intel) | OBS Studio 31 or newer | `…-macos-universal.pkg` |
| **Ubuntu** 24.04 or newer (64-bit Intel/AMD) | OBS Studio 31 or newer, installed with `apt` | `…-x86_64-linux-gnu.deb` |

Not sure which OBS version you have? Look in **Help → About**. Newer OBS versions can need a newer system than OpenFX does.

**Close OBS before you install, update or uninstall.**

## Windows: installer

1. Close OBS.
2. Run `openfx-for-obs-<version>-windows-x64-installer.exe`.
3. If Windows shows **"Windows protected your PC"**, click **More info → Run anyway**. The installer isn't code-signed, so Windows doesn't recognize it.
4. Allow the installer to make changes, then click **Install**.
5. Start OBS and [check that it works](#check-that-it-works).

If the installer says that **OpenFX is currently running**, OBS is still open. Close it, then click **OK**.

<!-- SCREENSHOT: the installer's Ready to Install page -->
> 📷 *Screenshot: the installer.*

## Windows: zip

Use the zip if you can't or don't want to run the installer.

1. Close OBS.
2. Press <kbd>Win</kbd>+<kbd>R</kbd>, type `C:\ProgramData\obs-studio` and press <kbd>Enter</kbd>. `ProgramData` is a hidden folder, so typing the path is the quickest way in.
3. Open the `plugins` folder. If there is none, create it.
4. Extract the zip there. You should end up with:

   ```text
   C:\ProgramData\obs-studio\plugins\openfx-for-obs\
   ├── bin\64bit\openfx-for-obs.dll
   └── data\
   ```

5. Start OBS and [check that it works](#check-that-it-works).

### Portable OBS

OBS in portable mode ignores the `ProgramData` folder, so the installer doesn't work for it. Copy the files from the zip into your portable OBS folder instead:

| From the zip | To your OBS folder |
|--------------|--------------------|
| the files in `openfx-for-obs\bin\64bit\` | `obs-plugins\64bit\` |
| everything in `openfx-for-obs\data\` | `data\obs-plugins\openfx-for-obs\` (create it) |

## macOS

1. Quit OBS.
2. Open `openfx-for-obs-<version>-macos-universal.pkg`.
3. If macOS refuses to open it because it can't check the developer, open **System Settings → Privacy & Security**, scroll down and click **Open Anyway**. Then confirm.
4. Follow the installer. It installs OpenFX for your user account only.
5. Start OBS and [check that it works](#check-that-it-works).

## Ubuntu

The OBS in Ubuntu 24.04's own software sources is too old (version 30). Install the current one from the OBS Project first:

```sh
sudo add-apt-repository ppa:obsproject/obs-studio
sudo apt update
sudo apt install obs-studio
```

Then close OBS, open a terminal in your download folder and run:

```sh
sudo apt install ./openfx-for-obs-*-x86_64-linux-gnu.deb
```

The package doesn't work with OBS installed from **Flatpak** or **Snap**: they can't see plugins installed with `apt`.

## Check that it works

1. In OBS, right-click a source or scene and choose **Filters**.
2. Under **Effect Filters**, click **+**.
3. The list should contain the filters ending in **(OpenFX)**: 3D Transform, Blur, Color Grade, Layer Effects and Lens.

<!-- SCREENSHOT: the + menu under Effect Filters with the five OpenFX filters -->
> 📷 *Screenshot: the OpenFX filters in the list.*

## Updating

Close OBS and install the new version the same way, over the old one. Your scenes and filter settings are kept: OBS stores them, not OpenFX.

## Uninstalling

Close OBS first.

| Installed with | How to remove it |
|----------------|------------------|
| Windows installer | **Settings → Apps → Installed apps → OpenFX → Uninstall** |
| Windows zip | Delete `C:\ProgramData\obs-studio\plugins\openfx-for-obs` |
| macOS | In Finder choose **Go → Go to Folder…**, enter `~/Library/Application Support/obs-studio/plugins` and delete `openfx-for-obs.plugin` |
| Ubuntu | `sudo apt remove openfx-for-obs` |

Delete only the OpenFX folder: other plugins live next to it.

OpenFX filters you leave in your scenes simply stop having an effect. They work again if you reinstall OpenFX.

## The filters don't show up

- **Restart OBS.** Plugins are loaded only when OBS starts.
- **Check your OBS version** in **Help → About**. It has to be 31 or newer.
- **Is OBS in Safe Mode?** The window title then says *SAFE MODE*, and no plugins from others are loaded. Choose **Help → Restart in Normal Mode**.
- **Is OpenFX switched off?** In OBS 33, open **Tools → Plugin Manager** and check that it's enabled. A **Legacy** label there is normal and doesn't stop OpenFX from working.
- **Look under Effect Filters**, not *Audio/Video Filters*.
- **Check the folders** (Windows zip). A common mistake is one folder too many, such as `plugins\openfx-for-obs-…\openfx-for-obs\bin`.
- **Read the log:** open **Help → Log Files → View Current Log** and search for `openfx-for-obs`. A working install has the line `[openfx-for-obs] plugin loaded successfully`.

Still stuck? [Open an issue](https://github.com/MaHl111/openfx-for-obs/issues) with your system, OBS version and the log. Have a look through the log before you post it: it can contain names from your computer, such as your user name in folder paths.
