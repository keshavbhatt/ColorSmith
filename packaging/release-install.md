
## Install or update

### Linux: Snap Store

[![Get it from the Snap Store](https://snapcraft.io/static/images/badges/en/snap-store-black.svg)](https://snapcraft.io/colorsmith)

```sh
sudo snap install colorsmith      # install
sudo snap refresh colorsmith      # update now (snaps also update by themselves)
```

### Linux: Flathub

```sh
flatpak install flathub com.ktechpit.colorsmith   # install
flatpak update com.ktechpit.colorsmith            # update
```

### Linux: AppImage

Download `colorsmith-${VERSION}-x86_64.AppImage` below, then:

```sh
chmod +x colorsmith-${VERSION}-x86_64.AppImage
./colorsmith-${VERSION}-x86_64.AppImage
```

It needs nothing installed and runs on x86_64 distributions from 2022 on. To update, download
the file of the new release and delete the old one; your settings and palettes stay.
`sha256sum -c colorsmith-${VERSION}-x86_64.AppImage.sha256` checks the download.

### Arch Linux: AUR

```sh
yay -S colorsmith      # install or update
```

### Windows 10 and 11 (64-bit)

[Get ColorSmith from the Microsoft Store](https://apps.microsoft.com/detail/9NKDXVM2KFBN), which keeps it up to date.

Or download `ColorSmith-Setup-v${VERSION}-Win64.exe` below and run it; run the new one over the old to
update. `ColorSmith-Portable-v${VERSION}-Win64.zip` needs no installation: extract it and start
ColorSmith.exe. `checksums.txt` has the SHA256 sums of both.

New versions reach each store some time after this release.
