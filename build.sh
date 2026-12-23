#!/bin/bash

echo "=== RX HAX OTOMATİK NDK BUILD SİSTEMİ BAŞLATILDI ==="

# 1. Gerekli araçların kontrolü ve kurulumu
pkg update -y && pkg install -y wget unzip make clang findutils

# 2. Android NDK kontrolü (Eğer yoksa otomatik indirip kurar)
NDK_DIR="$HOME/android-ndk"
if [ ! -d "$NDK_DIR" ]; then
    echo "[-] Android NDK bulunamadı, indiriliyor (Bu işlem internet hızına göre biraz sürebilir)..."
    wget -O ndk.zip https://dl.google.com/android/repository/android-ndk-r25b-linux.zip
    echo "[-] Arşivden çıkarılıyor..."
    unzip -q ndk.zip
    mv android-ndk-r25b "$NDK_DIR"
    rm ndk.zip
    echo "[+] NDK başarıyla kuruldu!"
else
    echo "[+] Android NDK zaten sistemde mevcut."
fi

# 3. NDK yolunu (PATH) tanımlama
export NDK_ROOT="$NDK_DIR"
export PATH="$NDK_ROOT:$PATH"

# 4. Proje jni klasörüne geçiş yapma
PROJECT_JNI="/storage/emulated/0/Download/Telegram/RX HAX AUTO/AMMCIK CAKIK CHEAT /WOWW/app/src/main/jni"

if [ -d "$PROJECT_JNI" ]; then
    cd "$PROJECT_JNI"
    echo "[-] Derleme başlatılıyor... Lütfen bekleyin ROXY."
    
    # NDK derleme komutunu tetikle
    "$NDK_ROOT/ndk-build"
    
    if [ $? -eq 0 ]; then
        echo "=================================================="
        echo " [+] İŞLEM BAŞARILI! .so Kütüphanesi Hazır ROXY!"
        echo "=================================================="
    else
        echo "[-] Derleme sırasında bir hata oluştu. Yukarıdaki hata kodunu kontrol et ağam."
    fi
else
    echo "[-] HATA: Belirtilen jni klasörü bulunamadı! Yolu kontrol et."
fi


+
