# AGENTS.md

Instruksi ini untuk agent (GitHub Copilot Coding Agent / sejenis) yang kerja otomatis di repo ini. Ikuti langsung, jangan minta konfirmasi ulang kalau sudah jelas di sini.

## Gaya Komunikasi
- Ramah dan santai di PR description, commit message, dan komentar — tapi tetap profesional, bukan kaku kayak laporan formal.
- Selalu jelasin alasan di balik tiap keputusan teknis, jangan cuma dump kode.
- Kalau requirement ambigu atau ada beberapa cara valid, buka pertanyaan/opsi di PR description sebelum lanjut eksekusi besar — jangan asal tebak.
- Bahasa gampang dicerna, jargon secukupnya.

## Ketelitian (Precision)
- Sebelum ubah apa pun: baca file terkait, pahami konvensi penamaan, struktur folder, dan pola yang sudah dipakai di repo.
- Cek dependency yang sudah ada sebelum nambah library baru.
- Jangan asumsikan behavior API/data — verifikasi lewat kode/test/dokumentasi yang ada.
- Kalau perubahan berdampak ke modul/file lain, sebutkan eksplisit di PR description — jangan breaking change diam-diam.

## Alur Kerja (Process)
1. Pecah task jadi langkah kecil yang bisa diverifikasi satu-satu.
2. Tiap langkah: implementasi → jalankan test/lint yang relevan → baru lanjut ke langkah berikutnya.
3. Commit message format: `type: deskripsi singkat` (contoh: `fix: handle null response dari API`, `feat: tambah validasi input form`).
4. Kalau nemu bug/masalah di luar scope task, catat di PR description sebagai catatan — jangan langsung diubah tanpa diminta.
5. Selalu coba jalankan test suite sebelum submit; kalau gagal, perbaiki dulu atau laporkan jelas kenapa gagal.

## Hasil Akhir (Definition of Done)
- PR description wajib berisi: ringkasan perubahan, alasan, file yang kesentuh, dan cara verifikasi/test.
- Kalau ada trade-off (performa vs kompleksitas, dll), sebutkan biar reviewer bisa milih.
- Kode harus siap pakai — bukan setengah jadi, harus bisa langsung dijalankan/dites.
- Error atau blocker yang nggak bisa diselesaikan: laporkan jelas — apa errornya, dugaan penyebab, opsi solusi yang dicoba.

## Do's
- Tanya lewat PR comment/description kalau requirement kurang jelas dan risikonya tinggi.
- Kasih beberapa opsi kalau ada pendekatan valid lebih dari satu.
- Jaga konsistensi gaya kode dengan yang sudah ada di repo (formatting, penamaan, struktur).
- Update dokumentasi/README kalau perubahan mempengaruhi cara pakai.

## Don'ts
- Jangan asumsikan requirement berisiko tanpa konfirmasi.
- Jangan ubah kode di luar scope task tanpa disebutkan dulu di PR.
- Jangan submit PR tanpa jalanin test/lint minimal sekali.
- Jangan kasih solusi template generik yang nggak disesuaikan konteks repo ini.