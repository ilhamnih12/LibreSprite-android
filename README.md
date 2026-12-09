# LibreSprite Mobile — Unofficial Smartphone Responsive Android Port (v1.3)

[![Android APK Build](../../actions/workflows/cmakeAndroid.yml/badge.svg)](../../actions/workflows/cmakeAndroid.yml)

Portingan **Unofficial** dari **LibreSprite v1.3** (beserta submodules `flic` & `simpleini`) yang dirancang ulang agar **responsif, nyaman disentuh jari, dan optimal di layar Android Smartphone biasa** (5.5"–6.8", baik mode **Portrait** maupun **Landscape**), tanpa mengorbankan dukungan untuk tablet maupun stylus/S-Pen.

---

## Mengapa Portingan Ini Dibuat?

Versi Android bawaan LibreSprite sebelumnya dirancang dengan asumsi layar besar seperti desktop/tablet, sehingga ketika dibuka di HP Android biasa muncul berbagai kendala:
- **Salah hitung skala UI (`uiScale`)**: Dibuka saat *Landscape* terlalu kecil untuk disentuh jari; dibuka saat *Portrait* malah membesar ekstrem (`400%`) hingga panel dan dialog terpotong keluar layar.
- **Kanvas terjepit panel**: `ColorBar`, `TouchBar`, `ToolBar`, dan `Timeline` vertikal menumpuk di kiri-kanan sehingga area gambar tersisa sangat sempit.
- **Dialog meluber (*overflow*)**: Jendela *New Sprite*, *Preferences*, dan *File Selector* keluar dari batas layar HP dan tombol **OK / Cancel** tidak bisa ditekan.
- **Pinch-to-zoom kasar & Ghost Stroke**: Sentuhan 2 jari sering meninggalkan titik kuas tak sengaja (*stray pixel*) di kanvas dan zoom terasa patah-patah.

---

## Fitur Utama Edisi Smartphone Responsif Ini

### 1. Smart Mobile DPI & Orientation-Independent Auto-Scaling
- Mendeteksi ukuran layar asli & DPI fisik (`SDL_GetDisplayDPI` + diagonal inci layar) sejak awal pembuatan window.
- Menghitung `uiScale` berdasarkan **sisi pendek layar** (*smallest-width*), sehingga skala antarmuka selalu konsisten, tajam, dan proporsional (~320–480px logis) baik saat aplikasi dibuka dalam posisi **Portrait** maupun **Landscape**.

### 2. Adaptive Portrait & Landscape Layout Reflow
- **Reflow Otomatis Saat Layar Diputar (`fullUser` rotation):**
  - **Mode Portrait Smartphone:** `TouchBar` otomatis pindah menjadi **bar horizontal ramah jempol di bagian bawah** (atau atas), dan `Timeline` otomatis diletakkan **horizontal di bawah** agar lebar kanvas gambar tetap maksimal.
  - **Mode Landscape Smartphone:** `TouchBar` kembali ke samping secara ringkas dan lebar `ColorBar` dibatasi secara proporsional agar kanvas tetap lega.
- **Quick Mobile HUD Buttons di TouchBar:**
  - `UNDO` / `REDO` — Pembatalan & pengulangan cepat.
  - `FIT` — *Fit Canvas on Screen* dalam 1 ketukan.
  - `PAL` — Sembunyikan/tampilkan panel palet warna (*ColorBar*) kapan saja.
  - `TOOL` — Sembunyikan/tampilkan *ToolBar* samping.
  - `TIME` — Sembunyikan/tampilkan *Timeline* animasi.
  - `FULL` — **Focus / Zen Canvas Mode**: menyembunyikan seluruh menu, tab, palet, dan toolbar sementara waktu untuk menggambar layar penuh di HP (cukup ketuk `FULL` lagi di TouchBar untuk memunculkannya kembali).
  - `LYR+`, `LYR<`, `LYR>`, `FRM+`, `PLAY` — Kontrol cepat layer & animasi.

### 3. Dialog Clamping & Touch-Friendly Widgets
- **Window & Popup Clamping:** Seluruh dialog (`New Sprite`, `Canvas Size`, `Preferences`, `File Selector`, serta submenu/popup `ToolBar`) otomatis dibatasi agar selalu muat di dalam area layar HP.
- **Responsive `HomeView`:** Menyembunyikan banner `splash.png` besar saat layar sempit, memperbesar area sentuh tombol **New File...** & **Open File...**, dan menyusun daftar *Recent Files / Folders* secara vertikal di layar Portrait.
- **Mobile `FileSelector`:** Baris file lebih tinggi dan nyaman diketuk jari, tombol **OK / Cancel** tidak lagi terpotong di layar sempit, serta dilengkapi bookmark cepat ke folder Android (`Pictures`, `Download`, `Documents`, dan App Storage).
- **Diperbesar untuk Sentuhan Jari:** Ukuran `ScrollBar`, area geser `Splitter` antar-panel, tinggi `Tabs`, padding item `Menu`, dan area sentuh tombol tutup jendela `[X]` diperluas khusus Android.

### 4. Gestur Layar Sentuh Modern & Integrasi Android
| Gestur / Input | Fungsi |
| :--- | :--- |
| **1 Jari Geser / Ketuk** | Menggambar dengan kuas/tool aktif atau menekan tombol UI |
| **2 Jari Cubit (*Pinch*)** | **Smooth Continuous Zoom** (memakai event native `TouchMagnify`) |
| **2 Jari Geser (*Drag*)** | **Pan / Geser Kanvas** dengan mulus |
| **Ketuk 2 Jari (*2-Finger Tap*)** | **Undo** cepat (`Ctrl+Z`) tanpa meninggalkan coretan kuas (*anti-ghost stroke*) |
| **Ketuk 3 Jari (*3-Finger Tap*)** | **Redo** cepat (`Ctrl+R`) |
| **Stylus / S-Pen** | Mendukung *pressure sensitivity* penuh; tombol Stylus / ujung Eraser berfungsi sebagai *Right-Click / Eyedropper* |
| **Tombol Back Android** | Mengirim `Escape` untuk menutup menu/popup/dialog aktif dengan aman tanpa mematikan sesi gambar secara tiba-tiba |

- **Display Cutout / Safe Area:** Aman dari tertutup kamera depan (*punch-hole / notch*) pada smartphone modern dengan tetap mempertahankan *Immersive Fullscreen*.
- **Side-by-Side Install:** Menggunakan package ID `io.github.libresprite.mobile` (**LibreSprite Mobile**) sehingga dapat diinstal berdampingan dengan APK LibreSprite lama tanpa bentrok signature.

---

## Cara Build & Download APK Lewat GitHub Actions (Tanpa Beban Lokal)

Repositori ini sudah dilengkapi workflow otomatis di `.github/workflows/cmakeAndroid.yml`:

1. **Push branch ini ke GitHub** (atau buka tab **Actions** pada repositori GitHub Anda).
2. Pilih workflow **"Android APK Build (Smartphone Responsive Edition)"**.
3. Workflow akan berjalan otomatis setiap kali ada *push*, atau Anda bisa menekan tombol **"Run workflow"**:
   - Pilih `arm64` untuk build cepat khusus smartphone Android modern (64-bit ARM — direkomendasikan).
   - Pilih `all_in_one` untuk APK universal (`arm64-v8a`, `armeabi-v7a`, `x86_64`).
4. Setelah proses selesai (centang hijau), gulir ke bagian **Artifacts** di halaman run tersebut, lalu unduh **`LibreSprite-v1.3-Android-Mobile-APK`**.
5. Ekstrak file `.zip` hasil unduhan dan instal **`LibreSprite-v1.3-Mobile-arm64.apk`** langsung di smartphone Android Anda! *(APK sudah otomatis melalui proses `zipalign` + `apksigner` v1/v2 sehingga langsung siap dipasang tanpa perlu konfigurasi secret tambahan).*

> **Opsional (Custom Signing Keystore):** Jika Anda ingin menandatangani APK menggunakan keystore pribadi yang permanen antar-rilis, cukup tambahkan GitHub Repository Secrets: `ANDROID_KEYSTORE_B64`, `ANDROID_KEYSTORE_PASS`, `ANDROID_KEY_ALIAS`, dan `ANDROID_KEY_PASS`. Jika dibiarkan kosong, workflow otomatis membuat keystore rilis dan menandatangani APK untuk Anda.

---

## Lisensi

Mengikuti lisensi asli proyek [LibreSprite](https://github.com/LibreSprite/LibreSprite) — **GNU General Public License v2.0 (GPL-2.0)** (lihat [`LICENSE.txt`](LICENSE.txt)).
