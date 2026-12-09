# ADVANCED PROMPT — Porting Unofficial LibreSprite v1.3 Responsive Android Smartphone Edition

> **Cara Pakai:** Kirimkan perintah `"Jalankan semua instruksi pada ADVANCED_PROMPT_ANDROID_PORT.md"` (atau `"Eksekusi advance prompt sekarang"`) untuk memulai proses implementasi penuh, pembuatan workflow GitHub Actions, commit, hingga siap build APK otomatis.

---

## Konteks & Tujuan Proyek
Berdasarkan audit terhadap source code resmi **LibreSprite v1.3** (beserta submodules `src/flic` & `third_party/simpleini` yang sudah diunduh ke repositori ini, serta proyek Android wrapper `ls-android-deps` yang sudah disiapkan pada direktori `android-patches/`), ditemukan akar masalah mengapa versi Android resmi hanya nyaman di tablet dan buruk di smartphone biasa:

1. **Bug & Salah Hitung Auto-Scale pada Layar Smartphone (`gui.cpp` & `sdl2_display.cpp`):**
   - `SDL2Display` menginisialisasi ukuran awal `800x600`, dan `init_module_gui()` menghitung `uiScale` hanya dari tinggi piksel mentah (`screenH >= 1200 -> uiScale 3`) tanpa memperhitungkan **DPI fisik (inches)** maupun **orientasi Portrait vs Landscape**. Akibatnya, di HP FHD+ (`1080x2400`), saat dibuka dalam mode Landscape (`screenH = 1080`), UI terlalu kecil untuk jari (`uiScale = 2` pada ~420 DPI); sedangkan saat dibuka dalam mode Portrait (`screenH = 2400`), `uiScale` melonjak ke `4` sehingga lebar logis layar tinggal `270px` dan seluruh panel menumpuk/terpotong!
2. **Layout Statis Berorientasi Desktop/Tablet (`main_window.xml` & `main_window.cpp`):**
   - Panel `ColorBar` (kiri), `TouchBar` (kiri/kanan), `ToolBar` (kiri/kanan), `ContextBar` (atas), `Timeline` (kanan/bawah), `MenuBar`, `TabsBar`, dan `StatusBar` semuanya tampil bersamaan tanpa kesadaran ruang layar sempit (*compact viewport*).
   - Di smartphone (baik *Landscape* maupun *Portrait*), panel-panel ini memakan >70% layar dan hanya menyisakan area kanvas gambar seukuran perangko.
   - `Timeline` dipaksa `verticalTimeline = true` di `#if defined(ANDROID)`, yang memotong lebar kanvas secara ekstrem pada mode Portrait smartphone.
3. **Ukuran Target Sentuh (*Touch Targets*) Terlalu Kecil:**
   - Tombol `TouchBar`, item `MenuBar`, `ToolBar`, `Tabs`, `Splitter` handle, `ScrollBar` (`12px` / `6px`), tombol `WindowCloseButton` ("X"), serta palet warna terlalu rapat untuk jari di layar 5.5"–6.7".
4. **Dialog & Jendela Meluber (*Overflow*) di Layar Sempit (`ui/window.cpp`, `file_selector`, `options`, `home_view`):**
   - Dialog seperti *New Sprite*, *File Selector*, dan *Preferences* memiliki ukuran minimum desktop sehingga keluar dari batas layar smartphone (terutama mode Portrait) dan tombol **OK / Cancel** tidak bisa ditekan.
   - `HomeView` menampilkan gambar `splash.png` besar secara horizontal yang mendorong daftar *Recent Files* keluar layar kecil.
5. **Input Layar Sentuh, Gestur, & Integrasi Sistem Android (`MainActivity.java` & `she/sdl2`):**
   - Pinch-to-zoom 2 jari di `MainActivity.java` masih menggunakan emulasi kasar `ACTION_SCROLL` bulat (`Math.round(zoom)`) dan klik tengah palsu yang terasa patah-patah, padahal engine LibreSprite sudah memiliki event halus `she::Event::TouchMagnify`!
   - Belum ada dukungan *Safe Area / Display Cutout (Notch/Punch-hole)* sehingga menu pojok tertutup kamera depan/lengkungan layar HP modern.
   - Tombol *Back* sistem Android belum dipetakan dengan aman (rawan menutup aplikasi tanpa sengaja saat sedang menggambar atau membuka popup/dialog).
   - Penyimpanan file terkunci di folder privat `Android/data/...` yang sulit diakses pengguna di Android 11–15 tanpa *Storage Picker / Share / Public Pictures export* yang ramah pengguna.
6. **GitHub Actions CI/CD (`cmakeAndroid.yml`):**
   - Workflow bawaan membutuhkan rahasia (`secrets.ANDROID_KEYSTORE_*`) yang menyebabkan build gagal pada repo fork/unofficial jika secret tidak diset, serta membangun semua arsitektur sekaligus secara lambat tanpa opsi debug/release keystore otomatis.

---

## Instruksi Eksekusi Agen (Step-by-Step Implementation Plan)

Bertindaklah sebagai **Senior C++ Engine & Android Mobile UI/UX Engineer**. Lakukan modifikasi menyeluruh pada source code LibreSprite v1.3 di repositori ini dan hasilkan portingan **LibreSprite Android Smartphone Responsive Edition (Unofficial)** dengan menjalankan seluruh tahapan berikut secara tuntas:

### Tahap 1: Sistem DPI-Aware Scaling & Deteksi Profil Perangkat (Phone vs Tablet)
1. Pada layer SDL2 (`src/she/sdl2/` & `src/she/system.h`) dan `src/app/modules/gui.cpp`:
   - Ambil ukuran layar asli dari `SDL_GetCurrentDisplayMode` / `SDL_GetDisplayDPI` saat membuat window di Android (jangan hardcode `800x600` sebelum membaca resolusi display Android).
   - Buat helper deteksi perangkat pintar (*Smart Mobile Profile*): hitung diagonal layar dalam inci atau *smallest-width dp* (`min(w, h) / density`) untuk membedakan **Smartphone** (`sw < 600dp` / layar < 7 inci) vs **Tablet**.
   - Hitung kombinasi optimal `screenScale` dan `uiScale` pada *first-run* Android secara otomatis agar lebar & tinggi efektif (*logical resolution*) pada smartphone selalu berada di zona ideal **~360px–480px pada sisi pendek** (nyaman disentuh jari namun semua dialog dan kanvas tetap muat utuh, serta konsisten baik dibuka saat Portrait maupun Landscape).
   - Tambahkan opsi skala tambahan atau *Auto Smartphone Scale* di menu *Preferences*.

### Tahap 2: Arsitektur UI Responsif Smartphone (Adaptive Portrait & Landscape Layout)
1. **Dynamic Orientation & Resize Reflow (`src/app/ui/main_window.cpp`, `data/widgets/main_window.xml`):**
   - Tangani event `ResizeDisplay` (termasuk saat rotasi layar smartphone Portrait <-> Landscape secara *real-time*) pada `MainWindow` untuk menyesuaikan tata letak secara otomatis:
     - **Mode Portrait Smartphone (`width < height`):**
       - Pindahkan/atur `Timeline` ke posisi **bawah (horizontal)** secara otomatis (jangan vertikal di samping), dengan tinggi proporsional (~22–25% tinggi layar) saat ditampilkan.
       - Susun `ColorBar` secara ringkas (lebar palet disesuaikan agar tidak memakan lebih dari ~15–18% lebar layar, atau mendukung mode lipat/toggle cepat).
       - Tempatkan `TouchBar` secara adaptif (horizontal/compact atau dapat di-toggle cepat) agar kanvas tetap maksimal di tengah.
     - **Mode Landscape Smartphone (`width >= height` dengan tinggi terbatas):**
       - Optimalkan tinggi `MenuBar`, `TabsBar`, `ContextBar`, dan `StatusBar` agar ringkas namun mudah disentuh, serta sembunyikan elemen sekunder saat mode *Zen / Focus Canvas* aktif.
2. **Quick Mobile HUD / Toggle Controls pada `MenuBar` atau `TouchBar`:**
   - Tambahkan tombol aksi cepat ramah jempol (*thumb-friendly*) di **TouchBar** default Android (`data/gui.xml` & `src/app/ui/touch_bar.cpp`):
     - `UNDO`, `REDO`
     - `ZOOM+`, `ZOOM-` / `FIT` (*Fit on Screen* satu ketukan)
     - `PAL` (Toggle sembunyi/tampilkan panel *ColorBar* agar kanvas bisa melebar penuh di layar HP!)
     - `TOOL` (Toggle sembunyi/tampilkan *ToolBar* / *ContextBar*)
     - `TIME` (Toggle *Timeline*)
     - `TAB` / `FULL` (*Focus/Zen Canvas Mode*: menyembunyikan panel samping sementara untuk menggambar layar penuh di HP)
   - Perbaiki `TouchBar::internalOrganize()` agar mendukung orientasi **Horizontal maupun Vertikal** sesuai `align()` container-nya, dilengkapi padding sentuh yang nyaman, serta *scrollable/wrapping* jika jumlah tombol melebihi panjang layar HP.

### Tahap 3: Optimasi Touch Targets, Dialog Clamping, & Mobile UX pada Widget Engine
1. **Clamping & Auto-Fit Semua Jendela/Dialog (`src/ui/window.cpp`, `src/ui/manager.cpp`, `src/ui/popup_window.cpp`):**
   - Pastikan di Android setiap `Window` dan `PopupWindow` yang dibuka (`remapWindow()`, `centerWindow()`, `openWindow()`) **tidak pernah melebihi ukuran layar** (`bounds.w <= display.w - margin`, `bounds.h <= display.h - margin`, dan koordinat `x, y >= safeMargin`).
   - Jika konten dialog lebih tinggi/lebar dari layar HP (mis. *Preferences*, *New Sprite*, *Canvas Size*, *Keyboard Shortcuts*), pastikan dialog menyesuaikan ukuran viewport dan tetap menampilkan tombol aksi utama (**OK / Cancel**).
2. **Perbaikan Widget Spesifik Smartphone:**
   - **`HomeView` (`data/widgets/home_view.xml` & `src/app/ui/home_view.cpp`):** Sembunyikan gambar `splash.png` besar saat lebar layar sempit (smartphone/portrait), perbesar tombol tautan **New File...** & **Open File...** menjadi ramah sentuhan, dan ubah splitter *Recent Files / Recent Folders* menjadi tumpukan vertikal (*vertical stack*) saat layar Portrait.
   - **`FileSelector` (`data/widgets/file_selector.xml` & `src/app/ui/file_selector.cpp`):** Buat baris daftar file lebih tinggi di Android agar mudah diketuk jari, sederhanakan baris bawah di layar sempit supaya tombol **OK** dan **Cancel** tidak terpotong ke kanan, dan tambahkan pintasan lokasi cepat ke folder penyimpanan dokumen aplikasi / *Shared Pictures*.
   - **Touch Padding & Hit Area (`skin.xml`, `scroll_bar.cpp`, `splitter.cpp`, `toolbar.cpp`, `tabs.cpp`, `menu.cpp`):**
     - Perbesar ukuran `scrollbar_size` & area sentuh (*hit-box*) pada `Splitter` sehingga menggeser pembatas panel dengan jari di layar HP menjadi mudah.
     - Perbesar padding item `Menu` & `MenuBar`, tinggi `Tabs` + tombol tutup tab, ikon `ToolBar` (serta dukung buka sub-grup tool dengan ketuk/tahan yang responsif di layar sentuh tanpa mouse hover), dan tombol `WindowCloseButton` `[X]`.

### Tahap 4: Peningkatan Layer Native Android (`android-patches/` -> `ls-android-deps` Overlay)
Modifikasi file proyek Android yang disiapkan di `android-patches/` (yang akan di-overlay ke folder `android/` saat proses build):
1. **Smooth Multi-Touch Pinch-to-Zoom & Two-Finger Pan (`MainActivity.java` & `she.cpp`):**
   - Tingkatkan pengolahan sentuhan 2 jari agar halus (mengirimkan delta zoom presisi / `TouchMagnify` atau scroll halus proporsional + pan 2 jari mulus tanpa *jitter*, serta mencegah coretan kuas tak sengaja / *ghost stroke* ketika jari kedua menyentuh layar dengan memperbarui *touch-slop / grace window*).
   - Dukung penuh *Stylus / S-Pen* (`InputDevice.SOURCE_STYLUS`, pressure sensitivity, serta tombol stylus sebagai klik kanan / eyedropper).
   - Tambahkan gestur *Long-Press* opsional atau dua-jari ketuk (*Two-Finger Tap* = **Undo**, *Three-Finger Tap* = **Redo** — standar emas aplikasi pixel art mobile!) langsung diterjemahkan ke shortcut `Ctrl+Z` / `Ctrl+R` atau event native.
2. **Display Cutout (Safe Area), Orientasi Fleksibel, & Back Button Guard:**
   - Ubah `AndroidManifest.xml` dan `MainActivity.java` agar mendukung `android:screenOrientation="fullUser"` (bebas putar Portrait & Landscape mengikuti sensor/pengguna) dan `configChanges="keyboard|keyboardHidden|orientation|screenSize|screenLayout|smallestScreenSize|uiMode"`.
   - Atur `layoutInDisplayCutoutMode` dan terapkan padding aman (*safe insets*) pada container `SDLSurface` supaya UI pojok kiri/kanan/atas tidak tertutup *punch-hole camera* atau *notch* smartphone modern, sekaligus menjaga mode *Immersive Sticky Fullscreen*.
   - Tangani tombol **Back** sistem Android (`KEYCODE_BACK` / `onBackPressed`): alih-alih langsung mematikan aktivitas atau diabaikan, kirimkan `Escape` (`SDLK_ESCAPE`) ke LibreSprite agar menutup popup/menu/dialog aktif terlebih dahulu!
3. **Identitas Unofficial Port & Kompatibilitas Android Modern:**
   - Gunakan `applicationId` tersendiri (misal `io.github.libresprite.mobile` dengan nama aplikasi **"LibreSprite Mobile"**) beserta FileProvider authority yang sesuai agar bisa diinstal berdampingan dengan versi lama tanpa bentrok signature.

### Tahap 5: Setup GitHub Actions Otomatis (Tanpa Beban Build Lokal)
Perbarui `.github/workflows/cmakeAndroid.yml` menjadi workflow CI/CD yang siap pakai 100% di repositori ini:
1. Trigger otomatis pada `push` (semua branch utama/kerja termasuk branch saat ini), `pull_request`, dan **`workflow_dispatch`** (bisa diklik manual dari tab *Actions* GitHub kapan saja, dengan pilihan build `arm64-v8a` cepat atau `all_in_one` universal).
2. Tahap build otomatis:
   - Checkout source code di repo ini (tanpa masalah submodule eksternal karena semua source sudah terintegrasi).
   - Setup JDK 17, Android SDK 35 + NDK, dan CMake >= 4.1 untuk langkah kode-generasi (`-DGEN_ONLY=ON`).
   - Clone `https://github.com/LibreSprite/ls-android-deps.git` ke `android/`, lalu **salin/timpa seluruh isi `android-patches/` ke `android/`** sehingga patch Java/JNI/Manifest/Gradle smartphone kita diterapkan otomatis.
   - Build APK menggunakan Gradle (`assembleArm64Release` & `assembleAll_in_oneRelease` atau sesuai pilihan input).
   - **Auto-Signing Cerdas:** Jika `secrets.ANDROID_KEYSTORE_B64` tersedia di repo, tanda tangani dengan keystore tersebut; **jika secret belum diatur (kosong)**, buat keystore rilis/debug deterministik secara otomatis menggunakan `keytool` lalu jalankan `zipalign` + `apksigner` agar APK yang dihasilkan **langsung siap diinstal di HP Android mana pun** tanpa error *"App not installed / Paket tidak valid"*!
   - Upload APK hasil build sebagai **GitHub Actions Artifact** (`LibreSprite-Mobile-arm64.apk` / `LibreSprite-Mobile-universal.apk`) dan dukung pembuatan GitHub Release otomatis saat membuat tag `v*`.

### Tahap 6: Dokumentasi & Verifikasi Kualitas Kode
1. Lakukan uji kompilasi tahap *host code-generation* atau *syntax/type check* ringan bila memungkinkan untuk memastikan tidak ada salah ketik C++/XML/Java/Gradle, serta validasi sintaks YAML GitHub Actions.
2. Tulis `README.md` (Bahasa Indonesia & Inggris) yang menjelaskan fitur khusus versi **Unofficial Smartphone Responsive Port**, daftar gestur layar sentuh (2-finger tap Undo, 3-finger tap Redo, Pinch Zoom, Stylus), kontrol cepat TouchBar, serta panduan cara mengunduh/mem-build APK lewat tab **GitHub Actions**.
3. Commit perubahan ke branch aktif dengan pesan commit yang rapi dan jelas.
