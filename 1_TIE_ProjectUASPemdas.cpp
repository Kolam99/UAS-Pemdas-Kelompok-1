#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
using namespace std;

const string NAMA_FILE = "lastcase_save.txt";
const string COUNTER_FILE = "lastcase_counter.txt";
bool inputHabis = false;

struct Lokasi {
    string nama;
    string deskripsi;
};

Lokasi lokasi[3] = {
    {"Perpustakaan", "Rak-rak buku tampak berantakan."},
    {"Laboratorium", "Beberapa dokumen penelitian berserakan."},
    {"Kantor", "Meja kerja Edward belum dirapikan."}
};

string tersangka[3] = {"Adrian", "Bella", "Clara"};
string alibi[3] = {
    "Katanya ia sedang merapikan dokumen di rumah.",
    "Katanya ia sedang bekerja di laboratorium.",
    "Katanya ia pulang lebih awal dari gedung."
};

int pelaku;
int dikecualikan[3];
int bentuk[3];
bool terverifikasi[3];

string nama;
int poin, kesempatan, aksi;
bool ditemukan[3];
bool diwawancara[3];

double benih;

void bersihkanBufferInput();
int bacaAngka();
string bacaNamaPemain();

double acak01();
int acakInt(int n);
int bacaDanPerbaruiCounter();
int hitungHashNama(const string& teks);
void siapkanBenih();

void tentukanTersangkaTakBersalah(int& i1, int& i2);
void aturPengecualianLokasi(int i1, int i2);
void aturBentukPetunjuk();
void aturVerifikasiAlibi(int i1, int i2);
void susunKasus();

int hitungBukti(int i = 0);
void kurangiPoin(int* p, int nilai);
void resetStatePemain();

string ambilTeksPetunjuk(int lok);
string ambilTeksPengecekan(int i);
string tentukanGrade(bool menang);

void tampilkanIntro();
void tampilkanMenuUtama();
void tampilkanMenuAksi();
void tampilkanDaftarLokasi();
void tampilkanDaftarTersangka();
void tampilkanLaporanBukti();
void tampilkanStatus();
void tampilkanAkhirPermainan(bool menang);

void prosesSelidikiLokasi();
void prosesWawancaraTersangka();
void prosesLaporanBukti();
bool prosesTuduhPelaku();
void prosesSimpanKeluar();

bool simpan();
bool muat();
void hapusSimpanan();

bool mulaiBaru();
void jalankanPutaranGame();

int main() {
    bool keluar = false;
    while (!keluar && !inputHabis) {
        tampilkanMenuUtama();
        int menu = bacaAngka();
        if (inputHabis) break;

        if (menu == 1) {
            if (mulaiBaru()) jalankanPutaranGame();
        } else if (menu == 2) {
            if (muat()) {
                cout << "Selamat datang kembali, Detektif " << nama << "!\n";
                jalankanPutaranGame();
            } else {
                cout << "Tidak ada data simpanan yang valid.\n";
            }
        } else if (menu == 3) {
            cout << "Terima kasih sudah bermain!\n";
            keluar = true;
        } else {
            cout << "Pilihan tidak valid!\n";
        }
    }
    return 0;
}

void bersihkanBufferInput() {
    cin.clear();
    cin.ignore(1000, '\n');
}

int bacaAngka() {
    int n;
    while (!(cin >> n)) {
        if (cin.eof()) {
            inputHabis = true;
            return 0;
        }
        bersihkanBufferInput();
        cout << "Masukkan angka saja: ";
    }
    cin.ignore(1000, '\n');
    return n;
}

string bacaNamaPemain() {
    string inputNama;
    cout << "\nMasukkan nama detektif: ";
    if (!getline(cin, inputNama)) {
        inputHabis = true;
        return "";
    }
    if (inputNama.empty()) return "Anonim";
    return inputNama;
}

double acak01() {
    benih += 1.0;
    double x = sin(benih * 12.9898) * 43758.5453;
    return x - floor(x);
}

int acakInt(int n) {
    int v = (int)floor(acak01() * n);
    if (v >= n) v = n - 1;
    if (v < 0) v = 0;
    return v;
}

int bacaDanPerbaruiCounter() {
    int hitungan = 0;
    ifstream in(COUNTER_FILE);
    if (in.is_open()) {
        if (!(in >> hitungan) || hitungan < 0) hitungan = 0;
    }
    in.close();

    ofstream out(COUNTER_FILE);
    if (out.is_open()) out << hitungan + 1 << "\n";
    out.close();

    return hitungan;
}

int hitungHashNama(const string& teks) {
    int hash = 0;
    for (size_t i = 0; i < teks.size(); i++) {
        hash = (hash * 31 + (unsigned char)teks[i]) % 10007;
    }
    return hash;
}

void siapkanBenih() {
    int hitungan = bacaDanPerbaruiCounter();
    int hash = hitungHashNama(nama);
    benih = hitungan * 37.0 + hash + 1;
    for (int i = 0; i < 5; i++) acak01();
}

void tentukanTersangkaTakBersalah(int& i1, int& i2) {
    i1 = -1;
    i2 = -1;
    for (int s = 0; s < 3; s++) {
        if (s == pelaku) continue;
        if (i1 == -1) i1 = s;
        else i2 = s;
    }
}

void aturPengecualianLokasi(int i1, int i2) {
    int a = acakInt(3);
    int b = (a + 1 + acakInt(2)) % 3;
    int c = 3 - a - b;
    dikecualikan[a] = i1;
    dikecualikan[b] = i2;
    dikecualikan[c] = (acakInt(2) == 0) ? i1 : i2;
}

void aturBentukPetunjuk() {
    for (int i = 0; i < 3; i++) {
        bentuk[i] = acakInt(2);
    }
}

void aturVerifikasiAlibi(int i1, int i2) {
    for (int i = 0; i < 3; i++) {
        terverifikasi[i] = false;
    }
    terverifikasi[i1] = (acakInt(2) == 0);
    terverifikasi[i2] = (acakInt(2) == 0);
}

void susunKasus() {
    pelaku = acakInt(3);
    int i1, i2;
    tentukanTersangkaTakBersalah(i1, i2);
    aturPengecualianLokasi(i1, i2);
    aturBentukPetunjuk();
    aturVerifikasiAlibi(i1, i2);
}

int hitungBukti(int i) {
    if (i >= 3) return 0;
    return (ditemukan[i] ? 1 : 0) + hitungBukti(i + 1);
}

void kurangiPoin(int* p, int nilai) {
    *p -= nilai;
}

void resetStatePemain() {
    poin = 100;
    kesempatan = 3;
    aksi = 0;
    for (int i = 0; i < 3; i++) {
        ditemukan[i] = false;
        diwawancara[i] = false;
    }
}

string ambilTeksPetunjuk(int lok) {
    int x = dikecualikan[lok];
    string sisa[2];
    int k = 0;
    for (int s = 0; s < 3; s++) {
        if (s != x) sisa[k++] = tersangka[s];
    }
    string c = tersangka[x];

    if (lok == 0) {
        if (bentuk[lok] == 0) return "Catatan akses menunjukkan hanya " + sisa[0] + " dan " + sisa[1] + " yang masuk perpustakaan malam itu.";
        return "Catatan akses menunjukkan " + c + " tidak masuk perpustakaan malam itu.";
    }
    if (lok == 1) {
        if (bentuk[lok] == 0) return "Dokumen penelitian di laboratorium hanya bisa dibuka oleh " + sisa[0] + " dan " + sisa[1] + ".";
        return "Sidik jari pada dokumen penelitian bukan milik " + c + ".";
    }
    if (bentuk[lok] == 0) return "Seorang saksi melihat sosok mirip " + sisa[0] + " atau " + sisa[1] + " di dekat kantor Edward.";
    return "Seorang saksi memastikan sosok di dekat kantor Edward bukan " + c + ".";
}

string ambilTeksPengecekan(int i) {
    if (terverifikasi[i]) return "Pengecekan: alibi TERBUKTI benar, " + tersangka[i] + " bersih.";
    return "Pengecekan: alibi belum bisa dibuktikan.";
}

string tentukanGrade(bool menang) {
    if (menang && aksi == 0 && kesempatan == 3) return "Grade: DETEKTIF HEBAT\n";
    if (menang && poin >= 80) return "Grade: DETEKTIF PROFESIONAL\n";
    if (menang && poin >= 60) return "Grade: DETEKTIF MAGANG\n";
    return "Grade: Resign aja mas, gausah jadi detektif, ga selesai tuh kasusnya, tidur aja sana\n";
}

void tampilkanIntro() {
    cout << "\n\nSelamat datang, Detektif " << nama << "!\n\n";
    cout << "Hari ini, masyarakat dikejutkan dengan tewasnya Presiden Edward yang ditemukan di dalam Rumah nya sendiri. Pelakunya adalah salah satu dari tiga tersangka yang sudah ditetapkan.\n\n";
    cout << "- Pelaku meninggalkan jejak di perpustakaan, laboratorium, dan kantor.\n";
    cout << "- Satu petunjuk saja tidak cukup, padukan petunjuk dan hasil wawancara.\n";
    cout << "- Kamu diberikan Poin aksi awal sebanyak 100. Setiap aksi MENGURANGI 5 poin, setiap salah tuduh MENGURANGI 30 poin.\n\n";
    cout << " BAIKLAH KALAU BEGITU! Apakah kamu sudah paham?! SEKARANG BANTU TEMUKAN PELAKUNYA!!\n\n\n";
}

void tampilkanMenuUtama() {
    cout << "\n=== THE LAST CASE ===\n";
    cout << "1. Game baru\n";
    cout << "2. Lanjutkan\n";
    cout << "3. Keluar\n";
    cout << "Pilih: ";
}

void tampilkanMenuAksi() {
    cout << "\n--- MENU ---\n";
    cout << "1. Selidiki lokasi (-5)\n";
    cout << "2. Wawancara tersangka (-5)\n";
    cout << "3. Laporan bukti (-5)\n";
    cout << "4. Status\n";
    cout << "5. Tuduh pelaku\n";
    cout << "6. Simpan & kembali ke menu awal\n";
    cout << "Pilih: ";
}

void tampilkanDaftarLokasi() {
    for (int i = 0; i < 3; i++) {
        cout << i + 1 << ". " << lokasi[i].nama << endl;
    }
}

void tampilkanDaftarTersangka() {
    for (int i = 0; i < 3; i++) {
        cout << i + 1 << ". " << tersangka[i] << endl;
    }
}

void tampilkanLaporanBukti() {
    cout << "--- Petunjuk lokasi ---\n";
    for (int i = 0; i < 3; i++) {
        cout << lokasi[i].nama << ": ";
        cout << (ditemukan[i] ? ambilTeksPetunjuk(i) : "Belum diselidiki.") << endl;
    }
    cout << "--- Hasil wawancara ---\n";
    for (int i = 0; i < 3; i++) {
        cout << tersangka[i] << ": ";
        if (diwawancara[i]) cout << (terverifikasi[i] ? "alibi terbukti benar (bersih)." : "alibi belum bisa dibuktikan.") << endl;
        else cout << "Belum diwawancara." << endl;
    }
}

void tampilkanStatus() {
    int persen = (int)round(hitungBukti() * 100.0 / 3.0);
    cout << "Nama      : " << nama << endl;
    cout << "Poin      : " << poin << endl;
    cout << "Kesempatan: " << kesempatan << endl;
    cout << "Bukti     : " << hitungBukti() << "/3 (" << persen << "%)\n";
}

void tampilkanAkhirPermainan(bool menang) {
    cout << "Poin akhir: " << poin << endl;
    cout << tentukanGrade(menang);
}

void prosesSelidikiLokasi() {
    tampilkanDaftarLokasi();
    cout << "Pilih lokasi: ";
    int pilihan = bacaAngka();
    if (inputHabis) return;

    if (pilihan < 1 || pilihan > 3) {
        cout << "Pilihan tidak valid!\n";
    } else if (ditemukan[pilihan - 1]) {
        cout << "Lokasi ini sudah diselidiki. Petunjuknya: " << ambilTeksPetunjuk(pilihan - 1) << endl;
    } else {
        ditemukan[pilihan - 1] = true;
        aksi++;
        kurangiPoin(&poin, 5);
        cout << lokasi[pilihan - 1].deskripsi << endl;
        cout << "PETUNJUK DITEMUKAN: " << ambilTeksPetunjuk(pilihan - 1) << "\n-5 poin\n";
    }
}

void prosesWawancaraTersangka() {
    tampilkanDaftarTersangka();
    cout << "Pilih tersangka: ";
    int pilihan = bacaAngka();
    if (inputHabis) return;

    if (pilihan < 1 || pilihan > 3) {
        cout << "Pilihan tidak valid!\n";
    } else {
        int t = pilihan - 1;
        if (diwawancara[t]) {
            cout << "Kamu sudah mewawancarai " << tersangka[t] << " (tanpa biaya poin).\n";
        } else {
            diwawancara[t] = true;
            aksi++;
            kurangiPoin(&poin, 5);
        }
        cout << tersangka[t] << ": " << alibi[t] << endl;
        cout << ambilTeksPengecekan(t) << endl;
        if (!terverifikasi[t]) cout << "(Alibi yang belum terbukti tidak otomatis berarti bersalah.)\n";
    }
}

void prosesLaporanBukti() {
    aksi++;
    kurangiPoin(&poin, 5);
    tampilkanLaporanBukti();
    cout << "-5 poin\n";
}

bool prosesTuduhPelaku() {
    tampilkanDaftarTersangka();
    cout << "Siapa pelakunya? ";
    int pilihan = bacaAngka();
    if (inputHabis) return false;

    if (pilihan < 1 || pilihan > 3) {
        cout << "Pilihan tidak valid!\n";
        return false;
    }
    if (pilihan == pelaku + 1) {
        cout << "\nKASUS TERPECAHKAN! " << tersangka[pelaku] << " pelakunya.\n";
        tampilkanAkhirPermainan(true);
        return true;
    }
    kesempatan--;
    kurangiPoin(&poin, 30);
    cout << "Tuduhan salah! -30 poin. Sisa kesempatan: " << kesempatan << endl;
    return false;
}

void prosesSimpanKeluar() {
    if (simpan()) cout << "Permainan disimpan.\n";
    else cout << "Gagal menyimpan permainan!\n";
}

bool simpan() {
    ofstream f(NAMA_FILE);
    if (!f.is_open()) return false;
    f << nama << "\n" << pelaku << "\n" << poin << "\n" << kesempatan << "\n" << aksi << "\n";
    for (int i = 0; i < 3; i++) {
        f << (ditemukan[i] ? 1 : 0) << "\n" << dikecualikan[i] << "\n" << bentuk[i] << "\n";
    }
    for (int i = 0; i < 3; i++) {
        f << (diwawancara[i] ? 1 : 0) << "\n" << (terverifikasi[i] ? 1 : 0) << "\n";
    }
    return true;
}

bool muat() {
    ifstream f(NAMA_FILE);
    if (!f.is_open()) return false;
    if (!getline(f, nama) || nama.empty()) return false;
    if (!(f >> pelaku >> poin >> kesempatan >> aksi)) return false;
    if (pelaku < 0 || pelaku > 2) return false;
    if (kesempatan < 1 || kesempatan > 3 || aksi < 0) return false;

    for (int i = 0; i < 3; i++) {
        int d;
        if (!(f >> d >> dikecualikan[i] >> bentuk[i])) return false;
        ditemukan[i] = (d != 0);
        if (dikecualikan[i] < 0 || dikecualikan[i] > 2 || dikecualikan[i] == pelaku) return false;
        if (bentuk[i] < 0 || bentuk[i] > 1) return false;
    }
    for (int i = 0; i < 3; i++) {
        int w, t;
        if (!(f >> w >> t)) return false;
        diwawancara[i] = (w != 0);
        terverifikasi[i] = (t != 0);
    }
    if (terverifikasi[pelaku]) return false;
    return true;
}

void hapusSimpanan() {
    ofstream f(NAMA_FILE);
}

bool mulaiBaru() {
    resetStatePemain();
    nama = bacaNamaPemain();
    if (inputHabis) return false;

    siapkanBenih();
    susunKasus();
    tampilkanIntro();
    return true;
}

void jalankanPutaranGame() {
    bool selesai = false;

    while (!selesai && kesempatan > 0 && !inputHabis) {
        tampilkanMenuAksi();
        int pilihan = bacaAngka();
        if (inputHabis) break;

        if (pilihan == 1) prosesSelidikiLokasi();
        else if (pilihan == 2) prosesWawancaraTersangka();
        else if (pilihan == 3) prosesLaporanBukti();
        else if (pilihan == 4) tampilkanStatus();
        else if (pilihan == 5) selesai = prosesTuduhPelaku();
        else if (pilihan == 6) {
            prosesSimpanKeluar();
            return;
        } else {
            cout << "Pilihan tidak valid!\n";
        }
    }

    if (!selesai && kesempatan == 0) {
        cout << "\nGAME OVER! Pelakunya adalah " << tersangka[pelaku] << ".\n";
        tampilkanAkhirPermainan(false);
    }
    if (selesai || kesempatan == 0) hapusSimpanan();
}