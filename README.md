# Sistem IoT dengan MQTT Privat

Proyek IoT yang memakai broker Mosquitto dengan username dan password. Akses tanpa kredensial yang benar akan ditolak.

## Struktur
- `src/main.cpp`: program mikrokontroler
- `broker/mosquitto.conf`: konfigurasi broker
- `web/pemantau.html`: halaman pemantau
- `bukti/`: bukti uji ditolak dan berhasil

## Cara Menjalankan
1. Salin `include/secrets.example.h` menjadi `include/secrets.h`, lalu isi nilainya.
2. Salin `web/config.example.js` menjadi `web/config.js`, lalu isi nilainya.
3. Buat akun MQTT: `mosquitto_passwd -c broker/passwd nama_user`
4. Jalankan broker: `mosquitto -c broker/mosquitto.conf -v`
5. Upload program lewat PlatformIO.
6. Buka `web/pemantau.html` di browser.

## Anggota
- Tiara Irsya Latifa (3312501026)
- Ayumi Chintya Maharani (3312501014)