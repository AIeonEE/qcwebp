# <img src="data/logo.png" width="64" alt=""> qcwebp

A Qt 6 Widgets frontend for converting local PNG and JPEG files with cwebp.

Select files in Dolphin and choose **Open With → qcwebp**, or use **Menu → Add files**.

Relative destinations are evaluated separately from each source folder. Enter a
single folder name under Subdirectory or use Custom path for nested paths.

Quality 100 still uses lossy encoding unless Lossless is checked.

<img src="/Qcwebp_gui.webp" alt="">


## Download qcwebp 0.1.2 for Ubuntu and Kubuntu

Choose the package matching your Ubuntu release (64-bit Intel or AMD). Run the
command in your download folder.

| Release | Download | Install |
| --- | --- | --- |
| 24.04 LTS | [**Download 24.04 .deb**](https://github.com/AIeonEE/qcwebp/releases/download/v0.1.2/qcwebp_0.1.2-1_ubuntu24.04_amd64.deb) | `sudo apt install ./qcwebp_0.1.2-1_ubuntu24.04_amd64.deb` |
| 26.04 LTS | [**Download 26.04 .deb**](https://github.com/AIeonEE/qcwebp/releases/download/v0.1.2/qcwebp_0.1.2-1_amd64.deb) | `sudo apt install ./qcwebp_0.1.2-1_amd64.deb` |

APT installs Qt and cwebp. To uninstall, run `sudo apt remove qcwebp`.
The [release page](https://github.com/AIeonEE/qcwebp/releases/tag/v0.1.2)
includes `SHA256SUMS` for both packages.

## Build and test

On Ubuntu 24.04 or 26.04 install `build-essential cmake qt6-base-dev qt6-wayland libqt6svg6 webp`.
The optional `desktop-file-utils` supplies desktop cache and validation tools.
No KDE Frameworks development packages are needed.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/qcwebp -- "first image.png" -second.jpg
```

Qt Test uses the offscreen platform and temporary files. Tests need cwebp on PATH.
The application leaves platform, style and palette selection to Qt and Plasma.

## Ubuntu and Kubuntu package

After building and testing, use CPack with `dpkg-dev` installed. Build on
the target release so the generated Qt dependencies match that release.

```sh
(umask 022 && cd build && cpack -G DEB)
sudo apt install ./build/qcwebp_0.1.2-1_amd64.deb
```

The example filename is for Ubuntu 26.04 amd64. The package installs into
`/usr` and includes the Dolphin launcher and icon. If switching from a
user-local installation, run `./uninstall.sh` after the package installs
so the old local executable and desktop entry cannot shadow the packaged ones.
Remove the system package with `sudo apt remove qcwebp`.

The package defaults to a local builder placeholder. For distribution, set
`-DCPACK_DEBIAN_PACKAGE_MAINTAINER="Name <email>"` when configuring CMake.

## User-local installation and removal

Run `./install.sh` as your normal user. It builds and installs under
`$HOME/.local`. The equivalent manual installation after building is

```sh
cmake --install build --prefix "$HOME/.local"
update-desktop-database "$HOME/.local/share/applications"
```

Ensure `$HOME/.local/bin` is on the login PATH inherited by Dolphin. If needed,
add `export PATH="$HOME/.local/bin:$PATH"` to your login profile and sign out
and back in. If Open With is stale, run `kbuildsycoca6` and reopen Dolphin.
The desktop entry declares PNG and JPEG support with `%F` and leaves default
associations alone.

Run `./uninstall.sh` to remove the binary, launcher and icon. The scripts
accept the same optional absolute `PREFIX` override. For a custom prefix,
include its bin and share directories in PATH and XDG_DATA_DIRS respectively.
Uninstallation leaves images and Qt settings intact. Use **Menu → Reset to
defaults** to clear conversion preferences.

## Conversion and verification

The app processes files sequentially. It checks for duplicate targets before
encoding. Resolve conflicts by changing the destination or opening a different
selection. A successful encode is published by atomic rename with overwrite
enabled, or by hard link with overwrite disabled. Filesystems without hard links
report an error in the latter mode. Hover over a row for its path and details.
Retry skips completed files. By default, a fully successful batch closes the window.

Check **Keep open after conversion** to clear the list after each successful
batch and keep your settings. The app remembers this choice. Drop PNG or JPEG
files into the window, then click **Convert**. You can add files in several
drops before converting. If a batch fails, skips files or is cancelled, retry
it or click **Clear list** to start over. Clearing the list leaves files on disk
untouched.

For a live Plasma Wayland check, select three images in Dolphin, leaving a fourth
unselected. Open them together with qcwebp. Verify one window, three rows and a
Wayland platform in **Menu → About**. Check Breeze light and dark, Tab navigation,
and the destination preview. Convert and check for three outputs and unchanged
originals. Repeat with overwrite disabled to check the skipped-file summary.
