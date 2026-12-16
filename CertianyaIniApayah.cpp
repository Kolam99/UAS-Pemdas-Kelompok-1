#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
using namespace std;

const string NAMA_FILE = "lastcase_save.txt";
const string COUNTER_FILE = "lastcase_counter.txt";
bool inputHabis = false;

// ---------- DATA TETAP ----------
string lokasi[3] = {"Perpustakaan", "Laboratorium", "Kantor"};
string tersangka[3] = {"Adrian", "Bella", "Clara"};
string alibi[3] = {
    "Katanya ia sedang merapikan dokumen di rumah.",
    "Katanya ia sedang bekerja di laboratorium.",
    "Katanya ia pulang lebih awal dari gedung."
};

// ---------- DATA KASUS (diacak tiap game baru) ----------
int pelaku;               // 0 = Adrian, 1 = Bella, 2 = Clara
int dikecualikan[3];      // tersangka tak bersalah yang "dicoret" oleh petunjuk tiap lokasi
int bentuk[3];            // gaya kalimat petunjuk: 0 = "hanya A dan B", 1 = "bukan C"
bool terverifikasi[3];    // true = alibi tersangka itu terbukti benar (berarti bersih)

// ---------- DATA PEMAIN ----------
string nama;
int poin, kesempatan, aksi;
bool ditemukan[3];
bool diwawancara[3];

// ---------- PENGACAK ----------
double benih;

double acak01() {
    benih += 1.0;
    double x = sin(benih * 12.9898) * 43758.5453;
    return x - floor(x);          // bagian pecahan: 0 sampai <1
}

int acakInt(int n) {
    int v = (int)floor(acak01() * n);
    if (v >= n) v = n - 1;
    if (v < 0) v = 0;
    return v;
}

// Benih = hitungan game (disimpan di file) + nilai dari nama pemain
void siapkanBenih() {
    int hitungan = 0;
    ifstream in(COUNTER_FILE);
    if (in.is_open()) {
        if (!(in >> hitungan) || hitungan < 0) hitungan = 0;
    }
    in.close();

    ofstream out(COUNTER_FILE);
    if (out.is_open()) out << hitungan + 1 << "\n";
    out.close();

    int hash = 0;
    for (size_t i = 0; i < nama.size(); i++) {
        hash = (hash * 31 + (unsigned char)nama[i]) % 10007;
    }
    benih = hitungan * 37.0 + hash + 1;
    for (int i = 0; i < 5; i++) acak01();   // pemanasan
}

// Menyusun kasus baru. Aturan:
// - tiap lokasi hanya mencoret SATU tersangka tak bersalah (jadi 1 lokasi tidak pernah cukup),
// - kedua tersangka tak bersalah dicoret minimal sekali (jadi 3 lokasi pasti cukup),
// - alibi pelaku tidak pernah terbukti, alibi tersangka lain terbukti dengan peluang 50%.
void susunKasus() {
    pelaku = acakInt(3);

    int i1 = -1, i2 = -1;
    for (int s = 0; s < 3; s++) {
        if (s == pelaku) continue;
        if (i1 == -1) i1 = s;
        else i2 = s;
    }

    int a = acakInt(3);                 // lokasi yang mencoret i1
    int b = (a + 1 + acakInt(2)) % 3;   // lokasi yang mencoret i2 (pasti beda dari a)
    int c = 3 - a - b;                  // lokasi sisanya
    dikecualikan[a] = i1;
    dikecualikan[b] = i2;
    dikecualikan[c] = (acakInt(2) == 0) ? i1 : i2;

    for (int i = 0; i < 3; i++) bentuk[i] = acakInt(2);

    for (int i = 0; i < 3; i++) terverifikasi[i] = false;
    terverifikasi[i1] = (acakInt(2) == 0);
    terverifikasi[i2] = (acakInt(2) == 0);
}

// ---------- TEKS PETUNJUK & WAWANCARA ----------

string teksPetunjuk(int lok) {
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

string teksPengecekan(int i) {
    if (terverifikasi[i]) return "Pengecekan: alibi TERBUKTI benar, " + tersangka[i] + " bersih.";
    return "Pengecekan: alibi belum bisa dibuktikan.";
}

// ---------- FUNGSI BANTU ----------
// Membaca angka dengan aman (input huruf tidak membuat program berulang terus)

int bacaAngka() {
    int n;
    while (!(cin >> n)) {
        if (cin.eof()) {
            inputHabis = true;
            return 0;
        }
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Masukkan angka saja: ";
    }
    cin.ignore(1000, '\n');
    return n;
}

int hitungBukti() {
    int jumlah = 0;
    for (int i = 0; i < 3; i++) {
        if (ditemukan[i]) jumlah++;
    }
    return jumlah;
}

void tampilkanGrade(bool menang) {
    if (menang && aksi == 0 && kesempatan == 3) cout << "Grade: DETEKTIF HEBAT\n";
    else if (menang && poin >= 80) cout << "Grade: DETEKTIF PROFESIONAL\n";
    else if (menang && poin >= 60) cout << "Grade: DETEKTIF MAGANG\n";
    else cout << "Grade: Resign aja mas, gausah jadi detektif, ga selesai tuh kasusnya, tidur aja sana\n";
}

// ---------- SIMPAN & MUAT ----------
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
    ofstream f(NAMA_FILE);   // membuka file otomatis mengosongkan isinya
}

// ---------- PERMAINAN ----------
bool mulaiBaru() {
    poin = 100;
    kesempatan = 3;
    aksi = 0;
    for (int i = 0; i < 3; i++) {
        ditemukan[i] = false;
        diwawancara[i] = false;
    }

    cout << "\nMasukkan nama detektif: ";
    if (!getline(cin, nama)) {
        inputHabis = true;
        return false;
    }
    if (nama.empty()) nama = "Anonim";

    siapkanBenih();
    susunKasus();

    cout << "\n\nSelamat datang, Detektif " << nama << "!\n\n";
    cout << "Hari ini, masyarakat dikejutkan dengan tewasnya Presiden Edward yang ditemukan di dalam Rumah nya sendiri. Pelakunya adalah salah satu dari tiga tersangka yang sudah ditetapkan.\n\n";
    cout << "- Pelaku meninggalkan jejak di perpustakaan, laboratorium, dan kantor.\n";
    cout << "- Satu petunjuk saja tidak cukup, padukan petunjuk dan hasil wawancara.\n";
    cout << "- Kamu diberikan Poin aksi awal sebanyak 100. Setiap aksi MENGURANGI 5 poin, setiap salah tuduh MENGURANGI 30 poin.\n\n";
    cout << " BAIKLAH KALAU BEGITU! Apakah kamu sudah paham?! SEKARANG BANTU TEMUKAN PELAKUNYA!!\n\n\n";
    return true;
}

void mainkan() {
    bool selesai = false;

    while (!selesai && kesempatan > 0 && !inputHabis) {
        cout << "\n--- MENU ---\n";
        cout << "1. Selidiki lokasi (-5)\n";
        cout << "2. Wawancara tersangka (-5)\n";
        cout << "3. Laporan bukti (-5)\n";
        cout << "4. Status\n";
        cout << "5. Tuduh pelaku\n";
        cout << "6. Simpan & kembali ke menu awal\n";
        cout << "Pilih: ";
        int pilihan = bacaAngka();
        if (inputHabis) break;

        if (pilihan == 1) {
            for (int i = 0; i < 3; i++) cout << i + 1 << ". " << lokasi[i] << endl;
            cout << "Pilih lokasi: ";
            pilihan = bacaAngka(); 
            if (inputHabis) break;
            if (pilihan < 1 || pilihan > 3) {
                cout << "Pilihan tidak valid!\n";
            } else if (ditemukan[pilihan - 1]) {
                cout << "Lokasi ini sudah diselidiki. Petunjuknya: " << teksPetunjuk(pilihan - 1) << endl;
            } else {
                ditemukan[pilihan - 1] = true;
                aksi++;
                poin -= 5;
                cout << "PETUNJUK DITEMUKAN: " << teksPetunjuk(pilihan - 1) << "\n-5 poin\n";
            }
        } else if (pilihan == 2) {
            for (int i = 0; i < 3; i++) cout << i + 1 << ". " << tersangka[i] << endl;
            cout << "Pilih tersangka: ";
            pilihan = bacaAngka();
            if (inputHabis) break;
            if (pilihan < 1 || pilihan > 3) {
                cout << "Pilihan tidak valid!\n";
            } else {
                int t = pilihan - 1;
                if (diwawancara[t]) {
                    cout << "Kamu sudah mewawancarai " << tersangka[t] << " (tanpa biaya poin).\n";
                } else {
                    diwawancara[t] = true;
                    aksi++;
                    poin -= 5;
                }
                cout << tersangka[t] << ": " << alibi[t] << endl;
                cout << teksPengecekan(t) << endl;
                if (!terverifikasi[t]) cout << "(Alibi yang belum terbukti tidak otomatis berarti bersalah.)\n";
            }
        } else if (pilihan == 3) {
            aksi++;
            poin -= 5;
            cout << "--- Petunjuk lokasi ---\n";
            for (int i = 0; i < 3; i++) {
                cout << lokasi[i] << ": ";
                cout << (ditemukan[i] ? teksPetunjuk(i) : "Belum diselidiki.") << endl;
            }
            cout << "--- Hasil wawancara ---\n";
            for (int i = 0; i < 3; i++) {
                cout << tersangka[i] << ": ";
                if (diwawancara[i]) cout << (terverifikasi[i] ? "alibi terbukti benar (bersih)." : "alibi belum bisa dibuktikan.") << endl;
                else cout << "Belum diwawancara." << endl;
            }
            cout << "-5 poin\n";
        } else if (pilihan == 4) {
            int persen = (int)round(hitungBukti() * 100.0 / 3.0);
            cout << "Nama      : " << nama << endl;
            cout << "Poin      : " << poin << endl;
            cout << "Kesempatan: " << kesempatan << endl;
            cout << "Bukti     : " << hitungBukti() << "/3 (" << persen << "%)\n";
        } else if (pilihan == 5) {
            for (int i = 0; i < 3; i++) cout << i + 1 << ". " << tersangka[i] << endl;
            cout << "Siapa pelakunya? ";
            pilihan = bacaAngka();
            if (inputHabis) break;
            if (pilihan < 1 || pilihan > 3) {
                cout << "Pilihan tidak valid!\n";
            } else if (pilihan == pelaku + 1) {
                selesai = true;
                cout << "\nKASUS TERPECAHKAN! " << tersangka[pelaku] << " pelakunya.\n";
                cout << "Poin akhir: " << poin << endl;
                tampilkanGrade(true);
            } else {
                kesempatan--;
                poin -= 30;
                cout << "Tuduhan salah! -30 poin. Sisa kesempatan: " << kesempatan << endl;
            }
        } else if (pilihan == 6) {
            if (simpan()) cout << "Permainan disimpan.\n";
            else cout << "Gagal menyimpan permainan!\n";
            return;
        } else {
            cout << "Pilihan tidak valid!\n";
        }
    }

    if (!selesai && kesempatan == 0) {
        cout << "\nGAME OVER! Pelakunya adalah " << tersangka[pelaku] << ".\n";
        cout << "Poin akhir: " << poin << endl;
        tampilkanGrade(false);
    }
    if (selesai || kesempatan == 0) hapusSimpanan();   // kasus sudah berakhir
}

int main() {
    bool keluar = false;
    while (!keluar && !inputHabis) {
        cout << "\n=== THE LAST CASE ===\n";
        cout << "1. Game baru\n";
        cout << "2. Lanjutkan\n";
        cout << "3. Keluar\n";
        cout << "Pilih: ";
        int menu = bacaAngka();
        if (inputHabis) break;

        if (menu == 1) {
            if (mulaiBaru()) mainkan();
        } else if (menu == 2) {
            if (muat()) {
                cout << "Selamat datang kembali, Detektif " << nama << "!\n";
                mainkan();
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
