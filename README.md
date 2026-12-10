<div align="left">
  <img width="96" alt="Phoca icon" src="https://github.com/user-attachments/assets/82f886fd-2ac8-4ba4-9e9e-5b1aa35bca84" />
  <h1>Phoca</h1>
</div>

**Lightweight, free and open-source desktop GUI for `yt-dlp` on GNU/Linux and Windows.**

Built with C++ and Qt6, Phoca wraps `yt-dlp` in a clean, native interface for downloading videos, audio, and entire playlists without dealing with command-line flags.

## ✨ Features

- **Multiple downloads:** Queue and download multiple videos or audio tracks at the same time.
- **Flexible formats:** Download video, audio-only, or both, with quality selection and format conversion.
- **Playlists & subtitles:** Grab full playlists and include subtitles with a single toggle.
- **Built-in updater:** Keeps `yt-dlp` up to date automatically, with a manual refresh option when needed.
- **Native & lightweight:** Written in C++ with Qt6 Widgets for fast startup and seamless desktop integration.

## 📥 Download
GNU/Linux and Windows binaries are available on [Releases](https://github.com/maxipardo/Phoca/releases).

## 📦 Compiling from source code
**Requirements (Ubuntu/Debian):**
```bash
sudo apt update
sudo apt install build-essential cmake git qt6-base-dev qt6-tools-dev ffmpeg
curl -fsSL [https://deno.land/install.sh](https://deno.land/install.sh) | sh
```
**Compiling:**
```bash
git clone [https://github.com/maxipardo/Phoca.git](https://github.com/maxipardo/Phoca.git)
cd Phoca
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

## 📸 Screenshots
<table>
  <tr>
    <td align="center" valign="middle">
      <img src="https://github.com/user-attachments/assets/97f0449b-e828-4274-812b-7eda1343f120" width="550" alt="Phoca yt-dlp GUI main window" />
    </td>
    <td align="center" valign="middle">
      <img src="https://github.com/user-attachments/assets/63117a9a-2b53-4d01-aa1a-fd5957bf1dc8" width="550" alt="Phoca download queue and progress" />
    </td>
  </tr>
  <tr>
    <td align="center" valign="middle">
      <img src="https://github.com/user-attachments/assets/7cb6eb72-7e8b-4eb3-80ac-c7ab884d45ab" width="550" alt="Phoca format and quality options" />
    </td>
    <td align="center" valign="middle">
      <img src="https://github.com/user-attachments/assets/b45043da-06e2-40e0-b447-25d8e359538e" width="550" alt="Phoca settings and interface" />
    </td>
  </tr>
</table>
