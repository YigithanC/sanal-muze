# Sanal Müze / Galeri

OpenGL ile geliştirilmiş, gerçek zamanlı 3D sanal müze uygulaması. Dört odadan oluşan müzede dünyaca ünlü tablo reprodüksiyonları, 3D sergi nesneleri ve dinamik aydınlatma sistemi bulunmaktadır.

---

## Özellikler

- 4 ayrı oda, her birinde farklı renk temalı ışıklandırma
- 8 tablo (Starry Night, Mona Lisa, The Scream, Guernica vb.)
- Tablolara yaklaşınca ekranda tablo adı gösterimi (HUD)
- Her tablonun üzerinde ayrı spotlight
- Açılıp kapanan el feneri (flashlight)
- Utah Teapot, küp, küre ve piramit sergi nesneleri
- Blinn-Phong aydınlatma modeli

---

## Kullanılan Kütüphaneler

| Kütüphane | Amaç |
|-----------|------|
| [GLFW](https://www.glfw.org/) | Pencere ve input yönetimi |
| [GLEW](https://glew.sourceforge.net/) | OpenGL extension yükleyici |
| [GLM](https://github.com/g-truc/glm) | Grafik matematiği (vektör, matris) |
| [stb_image](https://github.com/nothings/stb) | JPEG/PNG dosya yükleme |
| [stb_truetype](https://github.com/nothings/stb) | TTF font render (HUD yazıları) |

---

## Kurulum ve Derleme (Windows)

### Gereksinimler

- [MSYS2](https://www.msys2.org/) (UCRT64 ortamı)
- CMake ≥ 3.20
- Ninja

### 1. Adım: Bağımlılıkları Kur

MSYS2 UCRT64 terminalinde tek komutla tüm bağımlılıkları kur:

```bash
pacman -S mingw-w64-x86_64-cmake mingw-w64-x86_64-glfw mingw-w64-x86_64-glm mingw-w64-x86_64-glew mingw-w64-x86_64-stb
```

> **Not:** UCRT64 ortamı kullanıyorsan `x86_64` yerine `ucrt-x86_64` öneki de kullanılabilir:
> ```bash
> pacman -S mingw-w64-ucrt-x86_64-cmake \
>           mingw-w64-ucrt-x86_64-ninja \
>           mingw-w64-ucrt-x86_64-glfw \
>           mingw-w64-ucrt-x86_64-glew \
>           mingw-w64-ucrt-x86_64-glm \
>           mingw-w64-ucrt-x86_64-stb
> ```

### 2. Projeyi Derle

Proje kök klasöründe (PowerShell veya cmd):

```bat
cmake --preset msys2-debug
cmake --build build
```

### 3. Çalıştır

```bat
build\SanalMuze.exe
```

---

## Kontrol Tuşları

| Tuş | Eylem |
|-----|-------|
| `W / A / S / D` | İleri / Sol / Geri / Sağ hareket |
| `Mouse` | Kamerayı döndür |
| `F` | El fenerini aç / kapat |
| `ESC` | Çıkış |

---

## Proje Yapısı

```
sanal-muze/
├── src/
│   ├── main.cpp              # Ana uygulama
│   ├── Camera.cpp / .h       # Kamera sistemi
│   ├── Shader.cpp / .h       # Shader yükleyici
│   ├── TextRenderer.h        # HUD yazı sistemi
│   ├── teapot_data.h         # Utah Teapot Bezier verisi
│   ├── stb_image_impl.cpp    # stb_image implementasyonu
│   └── stb_truetype_impl.cpp # stb_truetype implementasyonu
├── shaders/
│   ├── basic.vert / .frag    # Ana aydınlatma shader'ı
│   ├── light.vert / .frag    # Işık kaynağı shader'ı
│   └── text.vert / .frag     # HUD metin shader'ı
├── image/                    # Tablo resimleri (JPEG)
├── CMakeLists.txt
├── CMakePresets.json
└── .gitignore
```
