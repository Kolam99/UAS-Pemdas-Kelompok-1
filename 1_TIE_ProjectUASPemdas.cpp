#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <ctime>
#include <cstring>
#include <cstdint>

using namespace std;

const int MAX_TRANSAKSI = 200;
const string NAMA_FILE = "keuangan_mahasiswa.txt";

struct Transaksi
{
    string tanggal;
    string tipe;
    string kategori;
    string catatan;
    int64_t nominal;
};

struct Akun
{
    char pin[10];
    int64_t pemasukanAwal;
    int64_t saldoSaatIni;
};

string getTanggalSekarang();
int getSisaHari();

int64_t hitungTotalRekursif(Transaksi riwayat[], int index, string tipeFilter);
void updateSaldo(int64_t *saldo, int64_t nominal, bool isPengeluaran);
int64_t hitungJatahHarian(int64_t saldoSaatIni, int sisaHari);
double hitungPersenSisa(int64_t saldoSaatIni, int64_t totalDanaBulanIni);
string getStatusKeuangan(int64_t saldoSaatIni, double persenSisa);

void simpanKeFile(Akun akun, Transaksi riwayat[], int jumlahData);
bool muatDariFile(Akun &akun, Transaksi riwayat[], int &jumlahData);

string pilihKategoriPengeluaran();
bool inputDataTransaksi(Transaksi &baru, bool isPengeluaran);
void tambahTransaksi(Akun &akun, Transaksi riwayat[], int &jumlahData, bool isPengeluaran);

void tampilkanDashboard(Akun akun, Transaksi riwayat[], int jumlahData);
void tampilkanSemuaRiwayat(Transaksi riwayat[], int jumlahData);
void tampilkanRiwayatPerKategori(Transaksi riwayat[], int jumlahData);
void menuRiwayat(Transaksi riwayat[], int jumlahData);
void tampilkanMenuUtama();

void buatAkunBaru(Akun &akunSaya, Transaksi riwayat[], int jumlahData);
bool verifikasiPin(Akun akunSaya);
void resetDataBulanan(Akun &akunSaya, Transaksi riwayat[], int &jumlahData);

int main()
{
    Akun akunSaya;
    Transaksi riwayat[MAX_TRANSAKSI];
    int jumlahData = 0;

    bool dataAda = muatDariFile(akunSaya, riwayat, jumlahData);

    if (!dataAda)
    {
        buatAkunBaru(akunSaya, riwayat, jumlahData);
    }
    else
    {
        bool loginSukses = verifikasiPin(akunSaya);
        if (!loginSukses)
        {
            cout << "Akses ditolak. Program keluar.\n";
            return 0;
        }
    }

    int menu;
    do
    {
        tampilkanDashboard(akunSaya, riwayat, jumlahData);
        tampilkanMenuUtama();
        cin >> menu;

        switch (menu)
        {
        case 1:
            tambahTransaksi(akunSaya, riwayat, jumlahData, true);
            simpanKeFile(akunSaya, riwayat, jumlahData);
            break;
        case 2:
            tambahTransaksi(akunSaya, riwayat, jumlahData, false);
            simpanKeFile(akunSaya, riwayat, jumlahData);
            break;
        case 3:
            menuRiwayat(riwayat, jumlahData);
            break;
        case 4:
            resetDataBulanan(akunSaya, riwayat, jumlahData);
            break;
        case 5:
            simpanKeFile(akunSaya, riwayat, jumlahData);
            cout << "Data tersimpan. Tetap hemat dan semangat kuliahnya!\n";
            break;
        default:
            cout << "Pilihan tidak valid!\n";
        }
    } while (menu != 5);

    return 0;
}

string getTanggalSekarang()
{
    time_t now = time(0);
    tm *ltm = localtime(&now);

    int hari = ltm->tm_mday;
    int bulan = 1 + ltm->tm_mon;
    int tahun = 1900 + ltm->tm_year;

    string strHari = (hari < 10 ? "0" : "") + to_string(hari);
    string strBulan = (bulan < 10 ? "0" : "") + to_string(bulan);

    return strHari + "/" + strBulan + "/" + to_string(tahun);
}

int getSisaHari()
{
    time_t now = time(0);
    tm *ltm = localtime(&now);
    int hariIni = ltm->tm_mday;

    int sisa = 30 - hariIni + 1;
    if (sisa <= 0)
        sisa = 1;
    return sisa;
}

int64_t hitungTotalRekursif(Transaksi riwayat[], int index, string tipeFilter)
{
    if (index < 0)
    {
        return 0;
    }

    int64_t nilaiSekarang = 0;
    if (riwayat[index].tipe == tipeFilter)
    {
        nilaiSekarang = riwayat[index].nominal;
    }

    return nilaiSekarang + hitungTotalRekursif(riwayat, index - 1, tipeFilter);
}

void updateSaldo(int64_t *saldo, int64_t nominal, bool isPengeluaran)
{
    if (isPengeluaran)
    {
        *saldo -= nominal;
    }
    else
    {
        *saldo += nominal;
    }
}

int64_t hitungJatahHarian(int64_t saldoSaatIni, int sisaHari)
{
    if (saldoSaatIni > 0)
    {
        return (int64_t)floor((double)saldoSaatIni / sisaHari);
    }
    return 0;
}

double hitungPersenSisa(int64_t saldoSaatIni, int64_t totalDanaBulanIni)
{
    if (totalDanaBulanIni > 0)
    {
        return round(((double)saldoSaatIni / totalDanaBulanIni) * 100.0);
    }
    return 0;
}

string getStatusKeuangan(int64_t saldoSaatIni, double persenSisa)
{
    if (saldoSaatIni <= 0)
    {
        return "[DARURAT] Saldo habis! Segera cari pinjaman/freelance.";
    }
    else if (persenSisa > 50)
    {
        return "[AMAN - MODE SULTAN] Keuangan masih sangat sehat.";
    }
    else if (persenSisa >= 20)
    {
        return "[WASPADA] Mulai kurangi jajan kopi & nongkrong.";
    }
    else
    {
        return "[KRITIS - MODE INDOMIE] Hemat ketat sampai akhir bulan!";
    }
}

void simpanKeFile(Akun akun, Transaksi riwayat[], int jumlahData)
{
    ofstream fileOut(NAMA_FILE);
    if (fileOut.is_open())
    {
        fileOut << akun.pin << endl;
        fileOut << akun.pemasukanAwal << " " << akun.saldoSaatIni << endl;
        fileOut << jumlahData << endl;

        for (int i = 0; i < jumlahData; i++)
        {
            fileOut << riwayat[i].tanggal << endl;
            fileOut << riwayat[i].tipe << endl;
            fileOut << riwayat[i].kategori << endl;
            fileOut << riwayat[i].catatan << endl;
            fileOut << riwayat[i].nominal << endl;
        }
        fileOut.close();
    }
    else
    {
        cout << "[Error] Gagal menyimpan data ke file!\n";
    }
}

bool muatDariFile(Akun &akun, Transaksi riwayat[], int &jumlahData)
{
    ifstream fileIn(NAMA_FILE);
    if (!fileIn.is_open())
    {
        return false;
    }

    fileIn >> akun.pin;
    fileIn >> akun.pemasukanAwal >> akun.saldoSaatIni;
    fileIn >> jumlahData;
    fileIn.ignore();

    for (int i = 0; i < jumlahData; i++)
    {
        getline(fileIn, riwayat[i].tanggal);
        getline(fileIn, riwayat[i].tipe);
        getline(fileIn, riwayat[i].kategori);
        getline(fileIn, riwayat[i].catatan);
        fileIn >> riwayat[i].nominal;
        fileIn.ignore();
    }
    fileIn.close();
    return true;
}

string pilihKategoriPengeluaran()
{
    int pilKat;
    cout << "\nPilih Kategori Pengeluaran:\n";
    cout << "1. Makan & Minum\n";
    cout << "2. Kos & Tagihan (Listrik/Air/Kuota)\n";
    cout << "3. Kuliah (Print/Buku/Tugas)\n";
    cout << "4. Nongkrong & Hiburan\n";
    cout << "5. Lain-lain\n";
    cout << "Pilihan (1-5): ";
    cin >> pilKat;

    switch (pilKat)
    {
    case 1:
        return "Makan & Minum";
    case 2:
        return "Kos & Tagihan";
    case 3:
        return "Kuliah";
    case 4:
        return "Nongkrong";
    default:
        return "Lain-lain";
    }
}

bool inputDataTransaksi(Transaksi &baru, bool isPengeluaran)
{
    baru.tanggal = getTanggalSekarang();
    baru.tipe = isPengeluaran ? "KELUAR" : "MASUK";
    baru.kategori = isPengeluaran ? pilihKategoriPengeluaran() : "Pemasukan Tambahan";

    cout << "Masukkan Nominal (Rp): ";
    cin >> baru.nominal;
    if (baru.nominal <= 0)
    {
        cout << "Nominal tidak valid!\n";
        return false;
    }

    cin.ignore();
    cout << "Catatan singkat      : ";
    getline(cin, baru.catatan);
    return true;
}

void tambahTransaksi(Akun &akun, Transaksi riwayat[], int &jumlahData, bool isPengeluaran)
{
    if (jumlahData >= MAX_TRANSAKSI)
    {
        cout << "Kapasitas riwayat bulan ini sudah penuh!\n";
        return;
    }

    Transaksi baru;
    if (!inputDataTransaksi(baru, isPengeluaran))
    {
        return;
    }

    riwayat[jumlahData] = baru;
    jumlahData++;
    updateSaldo(&akun.saldoSaatIni, baru.nominal, isPengeluaran);

    cout << "Transaksi berhasil dicatat!\n";
}

void tampilkanDashboard(Akun akun, Transaksi riwayat[], int jumlahData)
{
    int64_t totalKeluar = hitungTotalRekursif(riwayat, jumlahData - 1, "KELUAR");
    int64_t totalMasukTambahan = hitungTotalRekursif(riwayat, jumlahData - 1, "MASUK");
    int64_t totalDanaBulanIni = akun.pemasukanAwal + totalMasukTambahan;

    int sisaHari = getSisaHari();
    int64_t jatahHarian = hitungJatahHarian(akun.saldoSaatIni, sisaHari);
    double persenSisa = hitungPersenSisa(akun.saldoSaatIni, totalDanaBulanIni);

    cout << "\n============================================\n";
    cout << "       DASHBOARD KEUANGAN MAHASISWA         \n";
    cout << "============================================\n";
    cout << "Tanggal Hari Ini   : " << getTanggalSekarang() << " (Sisa " << sisaHari << " hari)\n";
    cout << "Total Dana Bulan   : Rp" << totalDanaBulanIni << "\n";
    cout << "Total Pengeluaran  : Rp" << totalKeluar << "\n";
    cout << "Sisa Saldo         : Rp" << akun.saldoSaatIni << " (" << persenSisa << "%)\n";
    cout << "--------------------------------------------\n";
    cout << "JATAH AMAN HARI INI: Rp" << jatahHarian << " / hari\n";
    cout << "--------------------------------------------\n";
    cout << "Status Keuangan    : " << getStatusKeuangan(akun.saldoSaatIni, persenSisa) << "\n";
    cout << "============================================\n";
}

void tampilkanSemuaRiwayat(Transaksi riwayat[], int jumlahData)
{
    cout << "\nNo | Tanggal    | Tipe   | Kategori      | Nominal     | Catatan\n";
    cout << "--------------------------------------------------------------------\n";
    for (int i = 0; i < jumlahData; i++)
    {
        cout << i + 1 << ". | "
             << riwayat[i].tanggal << " | "
             << riwayat[i].tipe << " | "
             << riwayat[i].kategori << " | Rp"
             << riwayat[i].nominal << " | "
             << riwayat[i].catatan << "\n";
    }
}

void tampilkanRiwayatPerKategori(Transaksi riwayat[], int jumlahData)
{
    string targetKat = pilihKategoriPengeluaran();
    int64_t subtotal = 0;

    cout << "\nRiwayat Kategori [" << targetKat << "]:\n";
    for (int i = 0; i < jumlahData; i++)
    {
        if (riwayat[i].tipe == "KELUAR" && riwayat[i].kategori == targetKat)
        {
            cout << "- [" << riwayat[i].tanggal << "] Rp" << riwayat[i].nominal << " (" << riwayat[i].catatan << ")\n";
            subtotal += riwayat[i].nominal;
        }
    }
    cout << "Total Pengeluaran " << targetKat << ": Rp" << subtotal << "\n";
}

void menuRiwayat(Transaksi riwayat[], int jumlahData)
{
    if (jumlahData == 0)
    {
        cout << "\nBelum ada catatan transaksi bulan ini.\n";
        return;
    }

    int pilihan;
    cout << "\n--- RIWAYAT TRANSAKSI ---\n";
    cout << "1. Tampilkan Semua Transaksi\n";
    cout << "2. Filter Pengeluaran per Kategori\n";
    cout << "Pilihan: ";
    cin >> pilihan;

    if (pilihan == 1)
    {
        tampilkanSemuaRiwayat(riwayat, jumlahData);
    }
    else if (pilihan == 2)
    {
        tampilkanRiwayatPerKategori(riwayat, jumlahData);
    }
}

void tampilkanMenuUtama()
{
    cout << "MENU UTAMA:\n";
    cout << "1. Catat Pengeluaran\n";
    cout << "2. Catat Pemasukan Tambahan\n";
    cout << "3. Lihat Riwayat & Filter Kategori\n";
    cout << "4. Reset Data (Mulai Bulan Baru)\n";
    cout << "5. Simpan & Keluar\n";
    cout << "Pilih menu (1-5): ";
}

void buatAkunBaru(Akun &akunSaya, Transaksi riwayat[], int jumlahData)
{
    cout << "=== SELAMAT DATANG DI ASISTEN KEUANGAN MAHASISWA ===\n";
    cout << "Buat PIN keamanan (maks 6 digit/huruf): ";
    cin >> akunSaya.pin;
    cout << "Masukkan uang bulanan / saldo awal (Rp): ";
    cin >> akunSaya.pemasukanAwal;
    akunSaya.saldoSaatIni = akunSaya.pemasukanAwal;
    simpanKeFile(akunSaya, riwayat, jumlahData);
    cout << "Akun berhasil dibuat!\n";
}

bool verifikasiPin(Akun akunSaya)
{
    char inputPin[10];
    int percobaan = 0;

    while (percobaan < 3)
    {
        cout << "Masukkan PIN Anda: ";
        cin >> inputPin;
        if (strcmp(akunSaya.pin, inputPin) == 0)
        {
            return true;
        }
        else
        {
            percobaan++;
            cout << "PIN salah! Sisa percobaan: " << (3 - percobaan) << "\n";
        }
    }
    return false;
}

void resetDataBulanan(Akun &akunSaya, Transaksi riwayat[], int &jumlahData)
{
    char konfirmasi;
    cout << "Yakin hapus semua riwayat & mulai bulan baru? (y/n): ";
    cin >> konfirmasi;
    if (konfirmasi == 'y' || konfirmasi == 'Y')
    {
        jumlahData = 0;
        cout << "Masukkan uang bulanan baru (Rp): ";
        cin >> akunSaya.pemasukanAwal;
        akunSaya.saldoSaatIni = akunSaya.pemasukanAwal;
        simpanKeFile(akunSaya, riwayat, jumlahData);
        cout << "Data berhasil di-reset untuk bulan baru!\n";
    }
}