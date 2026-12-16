#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <ctime>
#include <cstdint>

// ============================================================================
// ENUMS & KONSTANTA GLOBAL
// ============================================================================

enum class Difficulty { HARD = 1, MEDIUM = 2, EASY = 3 };
enum class TimeStage { PAGI = 0, SIANG = 1, SORE = 2, MALAM = 3 };
enum class DistanceLevel { DEKAT = 1, SEDANG = 2, JAUH = 3 };
enum class MapId { KOS = 0, KAMPUS = 1, KOPKEN = 2, HELENS = 3 };

enum class BuildingId {
    KAMAR_KOS = 0,
    DAPUR_KOS = 1,
    MINIMARKET_KOS = 2,
    WARTEG_KOS = 3,
    FOOD_COURT = 4,
    KELAS = 5,
    MINIMARKET_KAMPUS = 6,
    KAFE = 7,
    KOPKEN = 8,
    HELENS = 9
};

enum class ItemType { MAKANAN = 0, JAJAN = 1, OBAT = 2 };

enum class BudgetCategory {
    MAKAN = 0,
    TRANSPORT = 1,
    KULIAH = 2,
    TABUNGAN = 3,
    JAJAN = 4,
    LAINNYA = 5
};

enum class ActionCode {
    MAKAN,
    NUGAS,
    JAJAN,
    KULIAH,
    TIDUR,
    MANDI,
    MASAK,
    BELANJA,
    PARTY,
    KERJA_SHOPEE,
    KERJA_ESTEH,
    MINUM_OBAT,
    BEROBAT_RS,
    ISI_BENSIN,
    PINDAH_LOKASI
};

static const int MAX_INVENTORY = 20;
static const int MAX_TRANSACTIONS = 600;
static const int MAX_TASKS = 100;
static const int MAX_DAYS = 30;
static const double MAX_FUEL = 5.0;
static const int64_t FUEL_PRICE_PER_LITER = 10000;
static const char* SAVE_FILENAME = "savegame_30days_uk.dat";

// ============================================================================
// 1. RANDOM GENERATOR (SRP: Pembangkit Angka Acak)
// ============================================================================
class RandomGenerator {
private:
    uint64_t state;

public:
    RandomGenerator() {
        uint64_t seed = static_cast<uint64_t>(std::time(nullptr));
        state = (seed == 0) ? 88172645463325252ULL : seed;
    }

    uint64_t nextUint64() {
        uint64_t x = state;
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        state = x;
        return x;
    }

    int nextInt(int minVal, int maxVal) {
        if (maxVal <= minVal) return minVal;
        uint64_t span = static_cast<uint64_t>(maxVal - minVal + 1);
        return minVal + static_cast<int>(nextUint64() % span);
    }

    bool chance(int percent) {
        if (percent <= 0) return false;
        if (percent >= 100) return true;
        return nextInt(1, 100) <= percent;
    }
};

// ============================================================================
// 2. INPUT HELPER (SRP: Validasi & Pembacaan Input Terminal)
// ============================================================================
class InputHelper {
public:
    static bool tryParseInt64(const std::string& text, int64_t& outVal) {
        size_t start = 0;
        while (start < text.size() && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) {
            start++;
        }
        size_t end = text.size();
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
            end--;
        }
        if (start >= end) return false;

        bool negative = false;
        if (text[start] == '-') {
            negative = true;
            start++;
        } else if (text[start] == '+') {
            start++;
        }
        if (start >= end) return false;

        int64_t result = 0;
        for (size_t i = start; i < end; i++) {
            if (text[i] < '0' || text[i] > '9') return false;
            int digit = text[i] - '0';
            if (result > 900000000000000000LL) return false;
            result = result * 10 + digit;
        }
        outVal = negative ? -result : result;
        return true;
    }

    static bool tryParseDouble(const std::string& text, double& outVal) {
        size_t start = 0;
        while (start < text.size() && (text[start] == ' ' || text[start] == '\t' || text[start] == '\r')) {
            start++;
        }
        size_t end = text.size();
        while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t' || text[end - 1] == '\r')) {
            end--;
        }
        if (start >= end) return false;

        bool seenDot = false;
        double whole = 0.0;
        double frac = 0.0;
        double divisor = 10.0;
        for (size_t i = start; i < end; i++) {
            if (text[i] == '.' && !seenDot) {
                seenDot = true;
            } else if (text[i] >= '0' && text[i] <= '9') {
                int digit = text[i] - '0';
                if (!seenDot) {
                    whole = whole * 10.0 + digit;
                } else {
                    frac += digit / divisor;
                    divisor *= 10.0;
                }
            } else {
                return false;
            }
        }
        outVal = whole + frac;
        return true;
    }

    static int readIntRange(const std::string& prompt, int minVal, int maxVal) {
        while (true) {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line)) {
                return minVal;
            }
            int64_t val = 0;
            if (tryParseInt64(line, val) && val >= minVal && val <= maxVal) {
                return static_cast<int>(val);
            }
            std::cout << "  [!] Input tidak valid. Masukkan angka " << minVal << " - " << maxVal << ".\n";
        }
    }

    static int64_t readMoney(const std::string& prompt, int64_t minVal, int64_t maxVal) {
        while (true) {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line)) {
                return minVal;
            }
            int64_t val = 0;
            if (tryParseInt64(line, val) && val >= minVal && val <= maxVal) {
                return val;
            }
            std::cout << "  [!] Nominal tidak valid. Rentang: " << minVal << " - " << maxVal << ".\n";
        }
    }

    static bool readYesNo(const std::string& prompt) {
        while (true) {
            std::cout << prompt;
            std::string line;
            if (!std::getline(std::cin, line)) return false;
            if (!line.empty()) {
                char c = line[0];
                if (c == 'y' || c == 'Y') return true;
                if (c == 'n' || c == 'N' || c == 't' || c == 'T') return false;
            }
            std::cout << "  [!] Masukkan 'y' (ya) atau 'n' (tidak).\n";
        }
    }

    static void pause() {
        std::cout << "\nTekan [ENTER] untuk melanjutkan...";
        std::string dummy;
        std::getline(std::cin, dummy);
    }
};

// ============================================================================
// 3. FORMAT HELPER (SRP: Pemformatan Teks, Mata Uang, & Label)
// ============================================================================
class FormatHelper {
public:
    static int clampInt(int val, int low, int high) {
        if (val < low) return low;
        if (val > high) return high;
        return val;
    }

    static std::string formatRupiah(int64_t amount) {
        bool neg = amount < 0;
        int64_t absVal = neg ? -amount : amount;
        std::string digits = std::to_string(absVal);
        std::string formatted = "";
        int count = 0;
        for (int i = static_cast<int>(digits.size()) - 1; i >= 0; i--) {
            formatted = digits[static_cast<size_t>(i)] + formatted;
            count++;
            if (count % 3 == 0 && i > 0) {
                formatted = "." + formatted;
            }
        }
        return (neg ? "-Rp" : "Rp") + formatted;
    }

    static std::string formatBar(int value, int maxValue) {
        int slots = 10;
        int filled = clampInt(static_cast<int>(std::round((static_cast<double>(value) / maxValue) * slots)), 0, slots);
        std::string bar = "[";
        for (int i = 0; i < slots; i++) {
            bar += (i < filled) ? '#' : '-';
        }
        bar += "] " + std::to_string(value) + "/" + std::to_string(maxValue);
        return bar;
    }

    static std::string formatFuel(double liters) {
        int tenths = static_cast<int>(std::round(liters * 10.0));
        int whole = tenths / 10;
        int dec = tenths % 10;
        if (dec < 0) dec = -dec;
        return std::to_string(whole) + "." + std::to_string(dec) + " L";
    }

    static std::string stageName(TimeStage s) {
        switch (s) {
            case TimeStage::PAGI:  return "Pagi";
            case TimeStage::SIANG: return "Siang";
            case TimeStage::SORE:  return "Sore";
            case TimeStage::MALAM: return "Malam";
        }
        return "Pagi";
    }

    static std::string dayOfWeekName(int day) {
        static const char* names[7] = {
            "Senin", "Selasa", "Rabu", "Kamis", "Jumat", "Sabtu", "Minggu"
        };
        int idx = (day - 1) % 7;
        if (idx < 0) idx = 0;
        return names[idx];
    }

    static std::string mapName(MapId m) {
        switch (m) {
            case MapId::KOS:    return "Kos";
            case MapId::KAMPUS: return "Kampus";
            case MapId::KOPKEN: return "Kopken";
            case MapId::HELENS: return "The Helens";
        }
        return "Kos";
    }

    static std::string buildingName(BuildingId b) {
        switch (b) {
            case BuildingId::KAMAR_KOS:         return "Kamar Kos";
            case BuildingId::DAPUR_KOS:         return "Dapur Kos";
            case BuildingId::MINIMARKET_KOS:    return "Minimarket";
            case BuildingId::WARTEG_KOS:        return "Warteg";
            case BuildingId::FOOD_COURT:        return "Food Court";
            case BuildingId::KELAS:             return "Kelas";
            case BuildingId::MINIMARKET_KAMPUS: return "Minimarket";
            case BuildingId::KAFE:              return "Kafe";
            case BuildingId::KOPKEN:            return "Kopken";
            case BuildingId::HELENS:            return "Helens";
        }
        return "Kamar Kos";
    }

    static std::string distanceName(DistanceLevel d) {
        switch (d) {
            case DistanceLevel::DEKAT:  return "Dekat";
            case DistanceLevel::SEDANG: return "Sedang";
            case DistanceLevel::JAUH:   return "Jauh";
        }
        return "Dekat";
    }

    static std::string itemTypeName(ItemType t) {
        switch (t) {
            case ItemType::MAKANAN: return "Makanan";
            case ItemType::JAJAN:   return "Jajan";
            case ItemType::OBAT:    return "Obat";
        }
        return "Makanan";
    }

    static std::string difficultyName(Difficulty d) {
        switch (d) {
            case Difficulty::HARD:   return "Hard";
            case Difficulty::MEDIUM: return "Medium";
            case Difficulty::EASY:   return "Easy";
        }
        return "Medium";
    }

    static std::string categoryName(BudgetCategory c, bool hasMotor) {
        switch (c) {
            case BudgetCategory::MAKAN:     return "Makan";
            case BudgetCategory::TRANSPORT: return hasMotor ? "Bensin" : "Gojek";
            case BudgetCategory::KULIAH:    return "Keperluan Kuliah";
            case BudgetCategory::TABUNGAN:  return "Tabungan";
            case BudgetCategory::JAJAN:     return "Jajan";
            case BudgetCategory::LAINNYA:   return "Lainnya (Kos/Obat/Party)";
        }
        return "Lainnya";
    }
};

// ============================================================================
// 4. ITEM & INVENTORY (SRP: Entitas Item & Manajemen Tas Kapasitas 20)
// ============================================================================
class Item {
private:
    std::string name;
    ItemType type;
    int64_t price;
    int staminaGain;
    int moodGain;
    int healthGain;

public:
    Item() : name(""), type(ItemType::MAKANAN), price(0), staminaGain(0), moodGain(0), healthGain(0) {}

    Item(const std::string& n, ItemType t, int64_t p, int stam, int mood, int hp)
        : name(n), type(t), price(p), staminaGain(stam), moodGain(mood), healthGain(hp) {}

    const std::string& getName() const { return name; }
    ItemType getType() const { return type; }
    int64_t getPrice() const { return price; }
    int getStaminaGain() const { return staminaGain; }
    int getMoodGain() const { return moodGain; }
    int getHealthGain() const { return healthGain; }
};

class Inventory {
private:
    Item items[MAX_INVENTORY];
    int count;

public:
    Inventory() : count(0) {}

    void clear() { count = 0; }
    int getCount() const { return count; }
    bool isFull() const { return count >= MAX_INVENTORY; }

    bool addItem(const Item& item) {
        if (isFull()) return false;
        items[count++] = item;
        return true;
    }

    bool removeAt(int index) {
        if (index < 0 || index >= count) return false;
        for (int i = index; i < count - 1; i++) {
            items[i] = items[i + 1];
        }
        count--;
        return true;
    }

    const Item& getAt(int index) const { return items[index]; }

    int countByType(ItemType type) const {
        int total = 0;
        for (int i = 0; i < count; i++) {
            if (items[i].getType() == type) total++;
        }
        return total;
    }

    int getIndicesByType(ItemType type, int outIndices[MAX_INVENTORY]) const {
        int found = 0;
        for (int i = 0; i < count; i++) {
            if (items[i].getType() == type) {
                outIndices[found++] = i;
            }
        }
        return found;
    }
};

// ============================================================================
// 5. STAT CALCULATOR & PLAYER VITALS (SRP: Rumus Pengurangan & Kondisi Tubuh)
// ============================================================================
class StatCalculator {
public:
    // Persentase efektivitas stamina berdasarkan Health bar:
    // 100-70 -> Bugar (0%), 69-31 -> Lelah (15%), 30-0 -> Letih (tidak bisa aktivitas)
    static double getHealthPenaltyRate(int health) {
        if (health >= 70) return 0.0;
        if (health >= 31) return 0.15;
        return 0.30; // dipakai hanya untuk penalti pasif bila letih
    }

    // Persentase pengaruh Mood bar:
    // 100-70 -> Bahagia (5%), 69-50 -> Biasa saja (15%), 49-31 -> Stres (30%), 30-0 -> Depresi (50%)
    static double getMoodPenaltyRate(int mood) {
        if (mood >= 70) return 0.05;
        if (mood >= 50) return 0.15;
        if (mood >= 31) return 0.30;
        return 0.50;
    }

    // Rumus: X + H + M  => round(X * (1 + H + M))
    static int calculateHealthOrStaminaDrain(int baseX, int currentHealth, int currentMood) {
        if (baseX <= 0) return 0;
        double h = getHealthPenaltyRate(currentHealth);
        double m = getMoodPenaltyRate(currentMood);
        return static_cast<int>(std::round(static_cast<double>(baseX) * (1.0 + h + m)));
    }

    // Rumus: X + M  => round(X * (1 + M))
    static int calculateMoodDrain(int baseX, int currentMood) {
        if (baseX <= 0) return 0;
        double m = getMoodPenaltyRate(currentMood);
        return static_cast<int>(std::round(static_cast<double>(baseX) * (1.0 + m)));
    }
};

class PlayerVitals {
private:
    int health;
    int stamina;
    int mood;
    bool tookMedicineWhileSick;

public:
    PlayerVitals() : health(100), stamina(100), mood(100), tookMedicineWhileSick(false) {}

    void reset() {
        health = 100;
        stamina = 100;
        mood = 100;
        tookMedicineWhileSick = false;
    }

    void loadRaw(int h, int s, int m, bool med) {
        health = FormatHelper::clampInt(h, 0, 100);
        stamina = FormatHelper::clampInt(s, 0, 100);
        mood = FormatHelper::clampInt(m, 0, 100);
        tookMedicineWhileSick = med;
    }

    int getHealth() const { return health; }
    int getStamina() const { return stamina; }
    int getMood() const { return mood; }
    bool hasTakenMedicineWhileSick() const { return tookMedicineWhileSick; }

    // Tahapan Health: Sehat (51-100), Lesu (31-50), Sakit (0-30)
    std::string getHealthStageName() const {
        if (health >= 51) return "Sehat";
        if (health >= 31) return "Lesu";
        return "Sakit";
    }

    // Tahapan efektivitas Stamina (berdasarkan Health): Bugar (70-100), Lelah (31-69), Letih (0-30)
    std::string getStaminaEfficiencyName() const {
        if (health >= 70) return "Bugar";
        if (health >= 31) return "Lelah";
        return "Letih";
    }

    // Tahapan Mood: Bahagia (70-100), Biasa saja (50-69), Stres (31-49), Depresi (0-30)
    std::string getMoodStageName() const {
        if (mood >= 70) return "Bahagia";
        if (mood >= 50) return "Biasa saja";
        if (mood >= 31) return "Stres";
        return "Depresi";
    }

    bool isSick() const { return health <= 30; }
    bool isLesu() const { return health >= 31 && health <= 50; }
    bool isLetih() const { return health <= 30; }
    bool isLelah() const { return health >= 31 && health <= 69; }
    bool isHungry() const { return stamina <= 25; }
    bool isDepressed() const { return mood <= 30; }

    int previewStaminaCost(int baseStamina) const {
        return StatCalculator::calculateHealthOrStaminaDrain(baseStamina, health, mood);
    }

    int previewHealthCost(int baseHealth) const {
        return StatCalculator::calculateHealthOrStaminaDrain(baseHealth, health, mood);
    }

    int previewMoodCost(int baseMood) const {
        return StatCalculator::calculateMoodDrain(baseMood, mood);
    }

    bool canAffordActivity(int baseStamina, std::string& reasonOut) const {
        if (isLetih()) {
            reasonOut = "Kondisi kamu sedang LETIH/SAKIT (Health <= 30). Kamu tidak bisa beraktivitas! Istirahat, minum obat, atau berobat ke RS dulu.";
            return false;
        }
        int actualStamina = previewStaminaCost(baseStamina);
        if (stamina < actualStamina) {
            reasonOut = "Stamina tidak cukup! Butuh " + std::to_string(actualStamina)
                      + " stamina (tersedia " + std::to_string(stamina) + "). Makan atau tidur dulu.";
            return false;
        }
        return true;
    }

    void applyActivityDrain(int baseHealth, int baseStamina, int baseMood, bool warnHunger) {
        bool wasHungry = isHungry();
        int hDrain = StatCalculator::calculateHealthOrStaminaDrain(baseHealth, health, mood);
        int sDrain = StatCalculator::calculateHealthOrStaminaDrain(baseStamina, health, mood);
        int mDrain = StatCalculator::calculateMoodDrain(baseMood, mood);

        if (wasHungry && baseStamina > 0) {
            hDrain += 5;
            if (warnHunger) {
                std::cout << "  [!] Kamu beraktivitas dalam keadaan lapar! Health berkurang ekstra (-5).\n";
            }
        }

        health = FormatHelper::clampInt(health - hDrain, 0, 100);
        stamina = FormatHelper::clampInt(stamina - sDrain, 0, 100);
        mood = FormatHelper::clampInt(mood - mDrain, 0, 100);

        std::cout << "  -> Efek aktivitas: ";
        if (hDrain > 0) std::cout << "Health -" << hDrain << "  ";
        if (sDrain > 0) std::cout << "Stamina -" << sDrain << "  ";
        if (mDrain > 0) std::cout << "Mood -" << mDrain;
        std::cout << "\n";
    }

    void applyRawDelta(int dHealth, int dStamina, int dMood) {
        health = FormatHelper::clampInt(health + dHealth, 0, 100);
        stamina = FormatHelper::clampInt(stamina + dStamina, 0, 100);
        mood = FormatHelper::clampInt(mood + dMood, 0, 100);
    }

    void applySleep(bool hasAC) {
        double mult = hasAC ? 1.2 : 1.0;
        int dH = static_cast<int>(std::round(30.0 * mult));
        int dS = static_cast<int>(std::round(50.0 * mult));
        int dM = static_cast<int>(std::round(10.0 * mult));
        applyRawDelta(dH, dS, dM);
        std::cout << "  -> Tidur nyenyak" << (hasAC ? " (Bonus AC +20%)" : "")
                  << ": Health +" << dH << ", Stamina +" << dS << ", Mood +" << dM << ".\n";
    }

    void applyMedicine(int healAmount) {
        if (isSick()) {
            tookMedicineWhileSick = true;
            applyRawDelta(healAmount, 0, 0);
            std::cout << "  -> Obat diminum saat sakit (Health +" << healAmount
                      << "). Kamu akan sembuh total saat hari berganti.\n";
        } else {
            applyRawDelta(healAmount, 0, 0);
            std::cout << "  -> Obat diminum untuk memulihkan kondisi lesu (Health +" << healAmount << ").\n";
        }
    }

    void onNewDayMedicineRecovery() {
        if (tookMedicineWhileSick) {
            tookMedicineWhileSick = false;
            if (health < 60) {
                health = 60;
            }
            std::cout << "\n  [+] Efek obat bekerja! Hari berganti dan kamu telah sembuh (Health: " << health << ").\n";
        }
    }
};

// ============================================================================
// 6. KOS PROPERTY & CATALOG (SRP: Data & Daftar 5 Pilihan Kos)
// ============================================================================
class KosProperty {
private:
    int id;
    std::string name;
    DistanceLevel distanceToCampus;
    bool electricityIncluded;
    bool hasAC;
    bool privateBathroom;
    bool hasKitchen;
    bool fastWifi;
    int64_t rentPrice;

public:
    KosProperty()
        : id(1), name("Kos 1"), distanceToCampus(DistanceLevel::DEKAT),
          electricityIncluded(false), hasAC(true), privateBathroom(false),
          hasKitchen(true), fastWifi(false), rentPrice(1000000) {}

    KosProperty(int i, const std::string& n, DistanceLevel dist, bool elecInc,
                bool ac, bool privBath, bool kitchen, bool wifi, int64_t price)
        : id(i), name(n), distanceToCampus(dist), electricityIncluded(elecInc),
          hasAC(ac), privateBathroom(privBath), hasKitchen(kitchen),
          fastWifi(wifi), rentPrice(price) {}

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    DistanceLevel getDistanceToCampus() const { return distanceToCampus; }
    bool isElectricityIncluded() const { return electricityIncluded; }
    bool getHasAC() const { return hasAC; }
    bool hasPrivateBathroom() const { return privateBathroom; }
    bool getHasKitchen() const { return hasKitchen; }
    bool hasFastWifi() const { return fastWifi; }
    int64_t getRentPrice() const { return rentPrice; }

    int64_t getElectricityCost() const {
        if (electricityIncluded) return 0;
        return hasAC ? 200000 : 100000;
    }
};

class KosCatalog {
public:
    static KosProperty getKos(int id) {
        switch (id) {
            case 1: return KosProperty(1, "Kos 1 (Ketintang Dekat)",  DistanceLevel::DEKAT,  false, true,  false, true,  false, 1000000);
            case 2: return KosProperty(2, "Kos 2 (Ketintang Ekonomis)",DistanceLevel::DEKAT,  false, false, true,  false, true,  1000000);
            case 3: return KosProperty(3, "Kos 3 (Karah Nyaman)",     DistanceLevel::SEDANG, false, true,  true,  false, true,  1300000);
            case 4: return KosProperty(4, "Kos 4 (Gayungan Lengkap)", DistanceLevel::SEDANG, true,  true,  false, true,  false, 1300000);
            case 5: return KosProperty(5, "Kos 5 (Jemursari Eksklusif)",DistanceLevel::JAUH, true,  true,  true,  true,  true,  1500000);
            default: return getKos(1);
        }
    }
};

// ============================================================================
// 7. FINANCE MANAGER (SRP: Saldo, Rancangan Anggaran, & Catatan Keuangan)
// ============================================================================
struct Transaction {
    int day;
    TimeStage stage;
    std::string description;
    BudgetCategory category;
    int64_t amount; // positif = pemasukan, negatif = pengeluaran
};

class FinanceManager {
private:
    int64_t balance;
    int64_t plannedBudget[5]; // MAKAN, TRANSPORT, KULIAH, TABUNGAN, JAJAN
    int64_t actualSpent[6];   // + LAINNYA
    int64_t totalIncome;
    int64_t totalExpense;
    Transaction history[MAX_TRANSACTIONS];
    int historyCount;

public:
    FinanceManager() : balance(0), totalIncome(0), totalExpense(0), historyCount(0) {
        for (int i = 0; i < 5; i++) plannedBudget[i] = 0;
        for (int i = 0; i < 6; i++) actualSpent[i] = 0;
    }

    void reset() {
        balance = 0;
        totalIncome = 0;
        totalExpense = 0;
        historyCount = 0;
        for (int i = 0; i < 5; i++) plannedBudget[i] = 0;
        for (int i = 0; i < 6; i++) actualSpent[i] = 0;
    }

    int64_t getBalance() const { return balance; }
    int64_t getTotalIncome() const { return totalIncome; }
    int64_t getTotalExpense() const { return totalExpense; }
    int getHistoryCount() const { return historyCount; }
    const Transaction& getTransaction(int idx) const { return history[idx]; }

    void setInitialBalance(int64_t amount) { balance = amount; }

    void setBudgetPlan(BudgetCategory cat, int64_t amount) {
        int idx = static_cast<int>(cat);
        if (idx >= 0 && idx < 5) plannedBudget[idx] = amount;
    }

    int64_t getBudgetPlan(BudgetCategory cat) const {
        int idx = static_cast<int>(cat);
        return (idx >= 0 && idx < 5) ? plannedBudget[idx] : 0;
    }

    int64_t getActualSpent(BudgetCategory cat) const {
        int idx = static_cast<int>(cat);
        return (idx >= 0 && idx < 6) ? actualSpent[idx] : 0;
    }

    bool canAfford(int64_t cost) const { return balance >= cost; }

    bool spend(int day, TimeStage stage, const std::string& desc, BudgetCategory cat, int64_t cost) {
        if (cost < 0 || balance < cost) return false;
        balance -= cost;
        totalExpense += cost;
        int idx = static_cast<int>(cat);
        if (idx >= 0 && idx < 6) actualSpent[idx] += cost;
        recordTransaction(day, stage, desc, cat, -cost);
        return true;
    }

    void earn(int day, TimeStage stage, const std::string& desc, int64_t income) {
        if (income <= 0) return;
        balance += income;
        totalIncome += income;
        recordTransaction(day, stage, desc, BudgetCategory::LAINNYA, income);
    }

    void recordTransaction(int day, TimeStage stage, const std::string& desc, BudgetCategory cat, int64_t amount) {
        if (historyCount >= MAX_TRANSACTIONS) return;
        history[historyCount].day = day;
        history[historyCount].stage = stage;
        history[historyCount].description = desc;
        history[historyCount].category = cat;
        history[historyCount].amount = amount;
        historyCount++;
    }

    void loadSummaryRaw(int64_t bal, int64_t inc, int64_t exp, const int64_t plan[5], const int64_t actual[6]) {
        balance = bal;
        totalIncome = inc;
        totalExpense = exp;
        for (int i = 0; i < 5; i++) plannedBudget[i] = plan[i];
        for (int i = 0; i < 6; i++) actualSpent[i] = actual[i];
    }
};

// ============================================================================
// 8. TIME MANAGER (SRP: Siklus 30 Hari & 4 Tahap Waktu)
// ============================================================================
class TimeManager {
private:
    int day;
    TimeStage stage;
    bool sleptTonight;

public:
    TimeManager() : day(1), stage(TimeStage::PAGI), sleptTonight(false) {}

    void reset() {
        day = 1;
        stage = TimeStage::PAGI;
        sleptTonight = false;
    }

    void loadRaw(int d, int st, bool slept) {
        day = d;
        stage = static_cast<TimeStage>(FormatHelper::clampInt(st, 0, 3));
        sleptTonight = slept;
    }

    int getDay() const { return day; }
    TimeStage getStage() const { return stage; }
    bool hasSleptTonight() const { return sleptTonight; }
    bool isFinished() const { return day > MAX_DAYS; }

    void markSleptTonight() { sleptTonight = true; }

    // Mengembalikan true jika hari berganti; outMissedSleep true jika melewati malam tanpa tidur
    bool advanceOneStage(bool isSleepAction, bool& outMissedSleep) {
        outMissedSleep = false;
        if (isSleepAction && stage == TimeStage::MALAM) {
            sleptTonight = true;
        }
        int next = static_cast<int>(stage) + 1;
        if (next >= 4) {
            if (!sleptTonight && !isSleepAction) {
                outMissedSleep = true;
            }
            stage = TimeStage::PAGI;
            day++;
            sleptTonight = false;
            return true;
        }
        stage = static_cast<TimeStage>(next);
        return false;
    }
};

// ============================================================================
// 9. SHOP CATALOG (SRP: Daftar Menu Belanja & Menu Masak Dapur)
// ============================================================================
class ShopCatalog {
public:
    static int getMinimarketItems(Item out[10]) {
        out[0] = Item("Obat Kesehatan", ItemType::OBAT,  15000, 0,  0,  25);
        out[1] = Item("Es Krim",        ItemType::JAJAN, 10000, 0,  20, 0);
        out[2] = Item("Coklat",         ItemType::JAJAN, 15000, 0,  25, 0);
        return 3;
    }

    static int getKopkenItems(Item out[10]) {
        out[0] = Item("Americano",            ItemType::JAJAN, 15000, 0, 20, 0);
        out[1] = Item("Kopi Kenangan Mantan", ItemType::JAJAN, 20000, 0, 28, 0);
        out[2] = Item("Caramel Macchiato",    ItemType::JAJAN, 25000, 0, 32, 0);
        out[3] = Item("Matcha Latte",         ItemType::JAJAN, 22000, 0, 28, 0);
        out[4] = Item("Thai Tea",             ItemType::JAJAN, 18000, 0, 25, 0);
        out[5] = Item("Milo Dinosaurus",      ItemType::JAJAN, 22000, 0, 30, 0);
        out[6] = Item("Dutch Chocolate",      ItemType::JAJAN, 23000, 0, 30, 0);
        out[7] = Item("Lychee Punch",         ItemType::JAJAN, 18000, 0, 35, 0);
        return 8;
    }

    static int getBaksoItems(Item out[10]) {
        out[0] = Item("Bakso Biasa",   ItemType::MAKANAN, 10000, 20, 0, 0);
        out[1] = Item("Bakso Mie",     ItemType::MAKANAN, 12000, 12, 0, 0);
        out[2] = Item("Bakso Urat",    ItemType::MAKANAN, 13000, 23, 0, 0);
        out[3] = Item("Bakso Telur",   ItemType::MAKANAN, 15000, 25, 0, 0);
        out[4] = Item("Bakso Mercon",  ItemType::MAKANAN, 15000, 22, 0, 0);
        out[5] = Item("Bakso Beranak", ItemType::MAKANAN, 20000, 30, 0, 0);
        out[6] = Item("Bakso Jumbo",   ItemType::MAKANAN, 18000, 28, 0, 0);
        return 7;
    }

    static int getJusItems(Item out[10]) {
        out[0] = Item("Jus Alpukat",   ItemType::JAJAN,  8000, 5, 20, 0);
        out[1] = Item("Jus Mangga",    ItemType::JAJAN, 16000, 5, 12, 0);
        out[2] = Item("Jus Buah Naga", ItemType::JAJAN,  7000, 5, 18, 0);
        out[3] = Item("Jus Apel",      ItemType::JAJAN,  7000, 5, 18, 0);
        out[4] = Item("Jus Tomat",     ItemType::JAJAN,  6000, 5, 12, 0);
        out[5] = Item("Jus Durian",    ItemType::JAJAN, 10000, 8, 25, 0);
        out[6] = Item("Jus Semangka",  ItemType::JAJAN,  8000, 5, 20, 0);
        return 7;
    }

    static int getPenyetanItems(Item out[10]) {
        out[0] = Item("Paket Ayam Penyet",   ItemType::MAKANAN, 10000, 20, 0, 0);
        out[1] = Item("Paket Tempe Penyet",  ItemType::MAKANAN,  7000, 15, 0, 0);
        out[2] = Item("Paket Tahu Penyet",   ItemType::MAKANAN,  7000, 14, 0, 0);
        out[3] = Item("Paket Terong Penyet", ItemType::MAKANAN,  6000, 12, 0, 0);
        out[4] = Item("Tambah Nasi Putih",   ItemType::MAKANAN,  3000,  5, 0, 0);
        return 5;
    }

    static int getWartegItems(Item out[10]) {
        out[0] = Item("Nasi Ayam Geprek", ItemType::MAKANAN, 10000, 20, 0, 0);
        out[1] = Item("Nasi Ikan Goreng", ItemType::MAKANAN, 12000, 22, 0, 0);
        out[2] = Item("Nasi Campur",      ItemType::MAKANAN, 12000, 22, 0, 0);
        out[3] = Item("Nasi Cumi",        ItemType::MAKANAN, 15000, 25, 0, 0);
        return 4;
    }

    static int getCookingMenu(Item out[10]) {
        out[0] = Item("Nasi Goreng Telur",  ItemType::MAKANAN, 5000, 25, 0, 0);
        out[1] = Item("Nasi Telur Dadar",   ItemType::MAKANAN, 4000, 20, 0, 0);
        out[2] = Item("Mi Goreng",          ItemType::MAKANAN, 4000, 20, 0, 0);
        out[3] = Item("Nasi Tempe Orek",    ItemType::MAKANAN, 4000, 20, 0, 0);
        out[4] = Item("Nasi Ayam Kecap",    ItemType::MAKANAN, 9000, 35, 0, 0);
        out[5] = Item("Sayur Sop dan Nasi", ItemType::MAKANAN, 6000, 25, 0, 0);
        out[6] = Item("Nasi Tahu Goreng",   ItemType::MAKANAN, 3500, 18, 0, 0);
        return 7;
    }
};

// ============================================================================
// 10. WORLD MAP & TRANSPORT POLYMORPHISM (SRP: Peta & Perpindahan Transportasi)
// ============================================================================
class WorldMap {
public:
    static BuildingId getDefaultBuilding(MapId map) {
        switch (map) {
            case MapId::KOS:    return BuildingId::KAMAR_KOS;
            case MapId::KAMPUS: return BuildingId::KELAS;
            case MapId::KOPKEN: return BuildingId::KOPKEN;
            case MapId::HELENS: return BuildingId::HELENS;
        }
        return BuildingId::KAMAR_KOS;
    }

    static int getBuildingsInMap(MapId map, bool hasKitchen, BuildingId out[6]) {
        int n = 0;
        switch (map) {
            case MapId::KOS:
                out[n++] = BuildingId::KAMAR_KOS;
                if (hasKitchen) out[n++] = BuildingId::DAPUR_KOS;
                out[n++] = BuildingId::MINIMARKET_KOS;
                out[n++] = BuildingId::WARTEG_KOS;
                break;
            case MapId::KAMPUS:
                out[n++] = BuildingId::FOOD_COURT;
                out[n++] = BuildingId::KELAS;
                out[n++] = BuildingId::MINIMARKET_KAMPUS;
                out[n++] = BuildingId::KAFE;
                break;
            case MapId::KOPKEN:
                out[n++] = BuildingId::KOPKEN;
                break;
            case MapId::HELENS:
                out[n++] = BuildingId::HELENS;
                break;
        }
        return n;
    }

    // Jarak antar segmen berurutan: 0(Kos) - 1(Kampus) - 2(Kopken) - 3(Helens)
    static DistanceLevel getAdjacentSegmentDistance(int segIndex, DistanceLevel kosToCampus) {
        if (segIndex == 0) return kosToCampus;          // Kos <-> Kampus
        if (segIndex == 1) return DistanceLevel::DEKAT; // Kampus <-> Kopken
        return DistanceLevel::SEDANG;                   // Kopken <-> Helens
    }

    static int getRouteSegments(MapId from, MapId to, DistanceLevel kosToCampus, DistanceLevel outSegments[4]) {
        int a = static_cast<int>(from);
        int b = static_cast<int>(to);
        if (a == b) return 0;
        int low = (a < b) ? a : b;
        int high = (a < b) ? b : a;
        int count = 0;
        for (int s = low; s < high; s++) {
            outSegments[count++] = getAdjacentSegmentDistance(s, kosToCampus);
        }
        return count;
    }
};

struct TravelContext {
    PlayerVitals& vitals;
    FinanceManager& finance;
    bool hasMotor;
    double& fuel;
    int day;
    TimeStage stage;
    MapId fromMap;
    MapId toMap;
};

// Abstraksi OOP (Polimorfisme) untuk Alat Transportasi
class TransportMode {
public:
    virtual ~TransportMode() {}
    virtual std::string getName() const = 0;
    virtual std::string describeCost(const DistanceLevel segments[4], int segCount, const PlayerVitals& vitals) const = 0;
    virtual bool execute(const DistanceLevel segments[4], int segCount, TravelContext& ctx) const = 0;
};

class MotorTransport : public TransportMode {
private:
    static double fuelFor(DistanceLevel d) {
        if (d == DistanceLevel::DEKAT) return 0.1;
        if (d == DistanceLevel::SEDANG) return 0.2;
        return 0.5;
    }
    static int minutesFor(DistanceLevel d) {
        if (d == DistanceLevel::DEKAT) return 5;
        if (d == DistanceLevel::SEDANG) return 10;
        return 20;
    }

public:
    std::string getName() const override { return "Motor"; }

    std::string describeCost(const DistanceLevel segments[4], int segCount, const PlayerVitals&) const override {
        double totalFuel = 0.0;
        int totalMin = 0;
        for (int i = 0; i < segCount; i++) {
            totalFuel += fuelFor(segments[i]);
            totalMin += minutesFor(segments[i]);
        }
        return "Bensin " + FormatHelper::formatFuel(totalFuel) + ", Waktu " + std::to_string(totalMin) + " menit";
    }

    bool execute(const DistanceLevel segments[4], int segCount, TravelContext& ctx) const override {
        if (!ctx.hasMotor) {
            std::cout << "  [!] Kamu tidak memiliki motor.\n";
            return false;
        }
        double totalFuel = 0.0;
        int totalMin = 0;
        for (int i = 0; i < segCount; i++) {
            totalFuel += fuelFor(segments[i]);
            totalMin += minutesFor(segments[i]);
        }
        if (ctx.fuel + 0.001 < totalFuel) {
            std::cout << "  [!] Bensin tidak cukup! Butuh " << FormatHelper::formatFuel(totalFuel)
                      << ", tersisa " << FormatHelper::formatFuel(ctx.fuel) << ". Isi bensin dulu.\n";
            return false;
        }
        ctx.fuel -= totalFuel;
        if (ctx.fuel < 0.0) ctx.fuel = 0.0;
        std::cout << "  -> Naik Motor ke " << FormatHelper::mapName(ctx.toMap)
                  << " (" << totalMin << " menit, bensin -" << FormatHelper::formatFuel(totalFuel) << ").\n";
        return true;
    }
};

class GojekTransport : public TransportMode {
private:
    static int64_t costFor(DistanceLevel d) {
        if (d == DistanceLevel::DEKAT) return 10000;
        if (d == DistanceLevel::SEDANG) return 15000;
        return 20000;
    }
    static int minutesFor(DistanceLevel d) {
        if (d == DistanceLevel::DEKAT) return 10;
        if (d == DistanceLevel::SEDANG) return 15;
        return 20;
    }

public:
    std::string getName() const override { return "Gojek"; }

    std::string describeCost(const DistanceLevel segments[4], int segCount, const PlayerVitals&) const override {
        int64_t totalCost = 0;
        int totalMin = 0;
        for (int i = 0; i < segCount; i++) {
            totalCost += costFor(segments[i]);
            totalMin += minutesFor(segments[i]);
        }
        return FormatHelper::formatRupiah(totalCost) + ", Waktu " + std::to_string(totalMin) + " menit";
    }

    bool execute(const DistanceLevel segments[4], int segCount, TravelContext& ctx) const override {
        int64_t totalCost = 0;
        int totalMin = 0;
        for (int i = 0; i < segCount; i++) {
            totalCost += costFor(segments[i]);
            totalMin += minutesFor(segments[i]);
        }
        std::string desc = "Gojek: " + FormatHelper::mapName(ctx.fromMap) + " -> " + FormatHelper::mapName(ctx.toMap);
        if (!ctx.finance.spend(ctx.day, ctx.stage, desc, BudgetCategory::TRANSPORT, totalCost)) {
            std::cout << "  [!] Uang tidak cukup untuk Gojek (" << FormatHelper::formatRupiah(totalCost) << ").\n";
            return false;
        }
        std::cout << "  -> Naik Gojek ke " << FormatHelper::mapName(ctx.toMap)
                  << " (" << totalMin << " menit, biaya " << FormatHelper::formatRupiah(totalCost) << ").\n";
        return true;
    }
};

class WalkTransport : public TransportMode {
private:
    static void penaltyFor(DistanceLevel d, int& hp, int& stam, int& mood) {
        if (d == DistanceLevel::DEKAT) {
            hp += 10; stam += 10; mood += 5;
        } else if (d == DistanceLevel::SEDANG) {
            hp += 10; stam += 15; mood += 10;
        } else {
            hp += 10; stam += 20; mood += 10;
        }
    }

public:
    std::string getName() const override { return "Jalan Kaki"; }

    std::string describeCost(const DistanceLevel segments[4], int segCount, const PlayerVitals& vitals) const override {
        int h = 0, s = 0, m = 0;
        for (int i = 0; i < segCount; i++) penaltyFor(segments[i], h, s, m);
        return "Gratis | Estimasi: Health -" + std::to_string(vitals.previewHealthCost(h))
             + ", Stamina -" + std::to_string(vitals.previewStaminaCost(s))
             + ", Mood -" + std::to_string(vitals.previewMoodCost(m));
    }

    bool execute(const DistanceLevel segments[4], int segCount, TravelContext& ctx) const override {
        int h = 0, s = 0, m = 0;
        for (int i = 0; i < segCount; i++) penaltyFor(segments[i], h, s, m);

        std::string reason;
        if (!ctx.vitals.canAffordActivity(s, reason)) {
            std::cout << "  [!] Tidak bisa jalan kaki: " << reason << "\n";
            return false;
        }
        std::cout << "  -> Berjalan kaki ke " << FormatHelper::mapName(ctx.toMap) << ".\n";
        ctx.vitals.applyActivityDrain(h, s, m, true);
        return true;
    }
};

// ============================================================================
// 11. ACADEMIC MANAGER (SRP: Event Kampus, Jadwal Matkul, Tugas & Daring/Luring)
// ============================================================================
struct TaskItem {
    std::string courseName;
    int assignedDay;
    int dueDay;
    bool completed;
    bool expired;
};

struct ActiveEventInfo {
    bool hasEvent;
    bool isCampusEvent; // true = Event Kampus, false = Matkul Reguler
    std::string title;
    bool isOnline;
    int baseHealth;
    int baseStamina;
    int baseMood; // negatif = menambah mood (UKM Expo)
    bool requiresCampus;
};

class AcademicManager {
private:
    TaskItem tasks[MAX_TASKS];
    int taskCount;
    bool jadwalUnlocked;
    bool pkkmbFtAttrDecided;
    bool jasDone;
    int pkkmbUnivDaysDone; // bitmask hari 3..4 (day 3 -> bit 0, day 4 -> bit 1)
    int pkkmbFtDaysDone;   // bitmask hari 5..7
    int ukmExpoDaysDone;   // bitmask hari 15..17
    int osjurLastDayDone;
    int lastCourseAttendedDay;
    int lastCourseAttendedStage;

    // Status daring untuk tahap saat ini (di-roll 40% saat tahap berubah)
    int rolledDay;
    int rolledStage;
    bool currentClassOnline;

    // Statistik akademik
    int classesAttended;
    int campusEventsAttended;
    int tasksCompleted;
    int tasksMissed;
    int eventsMissed;

public:
    AcademicManager() { reset(); }

    void reset() {
        taskCount = 0;
        jadwalUnlocked = false;
        pkkmbFtAttrDecided = false;
        jasDone = false;
        pkkmbUnivDaysDone = 0;
        pkkmbFtDaysDone = 0;
        ukmExpoDaysDone = 0;
        osjurLastDayDone = 0;
        lastCourseAttendedDay = -1;
        lastCourseAttendedStage = -1;
        rolledDay = -1;
        rolledStage = -1;
        currentClassOnline = false;
        classesAttended = 0;
        campusEventsAttended = 0;
        tasksCompleted = 0;
        tasksMissed = 0;
        eventsMissed = 0;
    }

    bool isJadwalUnlocked() const { return jadwalUnlocked; }
    bool isPkkmbFtAttrDecided() const { return pkkmbFtAttrDecided; }
    void markPkkmbFtAttrDecided() { pkkmbFtAttrDecided = true; }
    void unlockJadwal() { jadwalUnlocked = true; }

    int getTaskCount() const { return taskCount; }
    const TaskItem& getTask(int i) const { return tasks[i]; }
    int getClassesAttended() const { return classesAttended; }
    int getCampusEventsAttended() const { return campusEventsAttended; }
    int getTasksCompleted() const { return tasksCompleted; }
    int getTasksMissed() const { return tasksMissed; }
    int getEventsMissed() const { return eventsMissed; }

    int countPendingTasks() const {
        int c = 0;
        for (int i = 0; i < taskCount; i++) {
            if (!tasks[i].completed && !tasks[i].expired) c++;
        }
        return c;
    }

    int getPendingTaskIndices(int out[MAX_TASKS]) const {
        int c = 0;
        for (int i = 0; i < taskCount; i++) {
            if (!tasks[i].completed && !tasks[i].expired) out[c++] = i;
        }
        return c;
    }

    void completeTaskAt(int index) {
        if (index >= 0 && index < taskCount && !tasks[index].completed && !tasks[index].expired) {
            tasks[index].completed = true;
            tasksCompleted++;
        }
    }

    static std::string getScheduledCourse(int day, TimeStage stage) {
        if (day <= 7) return "";
        int dow = (day - 1) % 7; // 0=Senin .. 6=Minggu
        if (dow == 0 && stage == TimeStage::SORE)  return "Agama";
        if (dow == 1 && stage == TimeStage::PAGI)  return "Arsitektur dan Organisasi Komputer";
        if (dow == 2 && stage == TimeStage::PAGI)  return "Pemrograman Dasar";
        if (dow == 2 && stage == TimeStage::SIANG) return "Etika Profesi";
        if (dow == 3 && stage == TimeStage::PAGI)  return "Aljabar Linier";
        if (dow == 3 && stage == TimeStage::SORE)  return "Interaksi Manusia dengan Komputer";
        if (dow == 4 && stage == TimeStage::SIANG) return "Matematika";
        return "";
    }

    void ensureStageRolled(int day, TimeStage stage, RandomGenerator& rng) {
        int st = static_cast<int>(stage);
        if (rolledDay != day || rolledStage != st) {
            rolledDay = day;
            rolledStage = st;
            currentClassOnline = rng.chance(40); // 40% daring
        }
    }

    ActiveEventInfo inspectCurrentEvent(int day, TimeStage stage, RandomGenerator& rng) {
        ensureStageRolled(day, stage, rng);
        ActiveEventInfo info;
        info.hasEvent = false;
        info.isCampusEvent = false;
        info.title = "";
        info.isOnline = false;
        info.baseHealth = 0;
        info.baseStamina = 0;
        info.baseMood = 0;
        info.requiresCampus = true;

        // 1. Pengambilan Jas: Hari 1
        if (day == 1 && !jasDone) {
            info.hasEvent = true;
            info.isCampusEvent = true;
            info.title = "Pengambilan Jas Almamater";
            info.baseHealth = 0;
            info.baseStamina = 20;
            info.baseMood = 10;
            info.requiresCampus = true;
            return info;
        }
        // 2. PKKMB Universitas: Hari 3-4
        if (day >= 3 && day <= 4) {
            int bit = 1 << (day - 3);
            if ((pkkmbUnivDaysDone & bit) == 0) {
                info.hasEvent = true;
                info.isCampusEvent = true;
                info.title = "PKKMB Universitas (Hari " + std::to_string(day - 2) + "/2)";
                info.baseHealth = 20;
                info.baseStamina = 40;
                info.baseMood = 30;
                info.requiresCampus = true;
                return info;
            }
        }
        // 3. PKKMB FT: Hari 5-7
        if (day >= 5 && day <= 7) {
            int bit = 1 << (day - 5);
            if ((pkkmbFtDaysDone & bit) == 0) {
                info.hasEvent = true;
                info.isCampusEvent = true;
                info.title = "PKKMB FT (Hari " + std::to_string(day - 4) + "/3)";
                info.baseHealth = 20;
                info.baseStamina = 50;
                info.baseMood = 20;
                info.requiresCampus = true;
                return info;
            }
        }
        // 4. OSJUR: Setiap Sabtu setelah PKKMB FT (hari > 7)
        int dow = (day - 1) % 7;
        if (day > 7 && dow == 5 && osjurLastDayDone != day) {
            info.hasEvent = true;
            info.isCampusEvent = true;
            info.title = "OSJUR";
            info.baseHealth = 30;
            info.baseStamina = 60;
            info.baseMood = 40;
            info.requiresCampus = true;
            return info;
        }
        // 5. UKM Expo: Hari 15-17 (cek dulu apakah ada matkul jam ini; jika tidak ada matkul, tampilkan UKM Expo)
        std::string course = getScheduledCourse(day, stage);
        bool courseAlreadyDone = (lastCourseAttendedDay == day && lastCourseAttendedStage == static_cast<int>(stage));
        if (!course.empty() && !courseAlreadyDone) {
            info.hasEvent = true;
            info.isCampusEvent = false;
            info.title = "Kuliah: " + course;
            info.isOnline = currentClassOnline;
            info.baseHealth = 15;
            info.baseStamina = 30;
            info.baseMood = 20;
            info.requiresCampus = !currentClassOnline;
            return info;
        }
        if (day >= 15 && day <= 17) {
            int bit = 1 << (day - 15);
            if ((ukmExpoDaysDone & bit) == 0) {
                info.hasEvent = true;
                info.isCampusEvent = true;
                info.title = "UKM Expo (UNESA Lidah Wetan)";
                info.baseHealth = 10;
                info.baseStamina = 30;
                info.baseMood = -10; // meningkatkan 10 mood
                info.requiresCampus = true;
                return info;
            }
        }

        return info;
    }

    void markEventCompleted(int day, TimeStage stage, const ActiveEventInfo& info) {
        if (!info.isCampusEvent) {
            lastCourseAttendedDay = day;
            lastCourseAttendedStage = static_cast<int>(stage);
            classesAttended++;
            // Buat tugas baru dengan tenggat sehari sebelum matkul minggu depan (+6 hari)
            if (taskCount < MAX_TASKS) {
                std::string courseName = getScheduledCourse(day, stage);
                tasks[taskCount].courseName = courseName;
                tasks[taskCount].assignedDay = day;
                tasks[taskCount].dueDay = day + 6;
                tasks[taskCount].completed = false;
                tasks[taskCount].expired = false;
                taskCount++;
                std::cout << "  [Tugas Baru] Tugas " << courseName
                          << " ditambahkan! Tenggat: Hari ke-" << (day + 6) << ".\n";
            }
            return;
        }

        campusEventsAttended++;
        if (day == 1 && !jasDone) {
            jasDone = true;
        } else if (day >= 3 && day <= 4) {
            pkkmbUnivDaysDone |= (1 << (day - 3));
        } else if (day >= 5 && day <= 7) {
            pkkmbFtDaysDone |= (1 << (day - 5));
            if (day == 7) {
                jadwalUnlocked = true;
                std::cout << "  [+] PKKMB FT selesai! Menu Jadwal Kuliah kini sudah terbuka.\n";
            }
        } else if (day > 7 && ((day - 1) % 7) == 5 && osjurLastDayDone != day) {
            osjurLastDayDone = day;
        } else if (day >= 15 && day <= 17) {
            ukmExpoDaysDone |= (1 << (day - 15));
        }
    }

    // Dipanggil setiap ganti hari untuk mengecek konsekuensi event terlewat & tenggat tugas
    void onDayChanged(int prevDay, int newDay, PlayerVitals& vitals) {
        if (prevDay == 7 && !jadwalUnlocked) {
            jadwalUnlocked = true;
            std::cout << "  [i] Masa PKKMB FT berakhir. Jadwal Kuliah kini tersedia di menu.\n";
        }
        // Cek event wajib yang terlewat di hari sebelumnya
        if (prevDay == 1 && !jasDone) {
            eventsMissed++;
            vitals.applyRawDelta(0, 0, -5);
            std::cout << "  [!] Kamu melewatkan Pengambilan Jas Almamater kemarin! (Mood -5)\n";
        }
        if (prevDay >= 3 && prevDay <= 4 && ((pkkmbUnivDaysDone & (1 << (prevDay - 3))) == 0)) {
            eventsMissed++;
            vitals.applyRawDelta(0, 0, -8);
            std::cout << "  [!] Kamu melewatkan PKKMB Universitas Hari ke-" << prevDay << "! (Mood -8)\n";
        }
        if (prevDay >= 5 && prevDay <= 7 && ((pkkmbFtDaysDone & (1 << (prevDay - 5))) == 0)) {
            eventsMissed++;
            vitals.applyRawDelta(0, 0, -8);
            std::cout << "  [!] Kamu melewatkan PKKMB FT Hari ke-" << prevDay << "! (Mood -8)\n";
        }
        if (prevDay > 7 && ((prevDay - 1) % 7) == 5 && osjurLastDayDone != prevDay) {
            eventsMissed++;
            vitals.applyRawDelta(0, 0, -10);
            std::cout << "  [!] Kamu melewatkan OSJUR hari Sabtu kemarin! (Mood -10)\n";
        }

        // Cek tugas kedaluwarsa
        for (int i = 0; i < taskCount; i++) {
            if (!tasks[i].completed && !tasks[i].expired && newDay > tasks[i].dueDay) {
                tasks[i].expired = true;
                tasksMissed++;
                vitals.applyRawDelta(0, 0, -10);
                std::cout << "  [!] Tenggat Tugas " << tasks[i].courseName
                          << " terlewat! Nilai terdampak & Mood -10.\n";
            }
        }
    }

    // Serialisasi helper getters/setters untuk SaveManager
    void exportFlags(int out[13]) const {
        out[0] = jadwalUnlocked ? 1 : 0;
        out[1] = pkkmbFtAttrDecided ? 1 : 0;
        out[2] = jasDone ? 1 : 0;
        out[3] = pkkmbUnivDaysDone;
        out[4] = pkkmbFtDaysDone;
        out[5] = ukmExpoDaysDone;
        out[6] = osjurLastDayDone;
        out[7] = lastCourseAttendedDay;
        out[8] = lastCourseAttendedStage;
        out[9] = classesAttended;
        out[10] = campusEventsAttended;
        out[11] = tasksCompleted;
        out[12] = tasksMissed;
    }

    void importFlags(const int in[13], int missedEv, int rDay, int rStage, bool online) {
        jadwalUnlocked = (in[0] != 0);
        pkkmbFtAttrDecided = (in[1] != 0);
        jasDone = (in[2] != 0);
        pkkmbUnivDaysDone = in[3];
        pkkmbFtDaysDone = in[4];
        ukmExpoDaysDone = in[5];
        osjurLastDayDone = in[6];
        lastCourseAttendedDay = in[7];
        lastCourseAttendedStage = in[8];
        classesAttended = in[9];
        campusEventsAttended = in[10];
        tasksCompleted = in[11];
        tasksMissed = in[12];
        eventsMissed = missedEv;
        rolledDay = rDay;
        rolledStage = rStage;
        currentClassOnline = online;
    }

    void exportRollState(int& rDay, int& rStage, bool& online) const {
        rDay = rolledDay;
        rStage = rolledStage;
        online = currentClassOnline;
    }

    void addLoadedTask(const TaskItem& t) {
        if (taskCount < MAX_TASKS) tasks[taskCount++] = t;
    }
};

// ============================================================================
// 12. PLAYER STATE (SRP: Agregasi State Sesi Permainan)
// ============================================================================
class PlayerState {
public:
    Difficulty difficulty;
    KosProperty kos;
    bool hasMotor;
    double fuel;
    MapId currentMap;
    BuildingId currentBuilding;
    bool ateThisStage;
    bool droppedOut;

    // Statistik tambahan untuk layar akhir
    int workCount;
    int cookCount;
    int partyCount;
    int hospitalCount;

    PlayerVitals vitals;
    Inventory inventory;
    FinanceManager finance;
    TimeManager time;
    AcademicManager academic;

    PlayerState() { reset(); }

    void reset() {
        difficulty = Difficulty::MEDIUM;
        kos = KosCatalog::getKos(1);
        hasMotor = false;
        fuel = 0.0;
        currentMap = MapId::KOS;
        currentBuilding = BuildingId::KAMAR_KOS;
        ateThisStage = false;
        droppedOut = false;
        workCount = 0;
        cookCount = 0;
        partyCount = 0;
        hospitalCount = 0;
        vitals.reset();
        inventory.clear();
        finance.reset();
        time.reset();
        academic.reset();
    }
};

// ============================================================================
// 13. SAVE MANAGER (SRP: Auto-Save & Load Game ke File dengan <fstream>)
// ============================================================================
class SaveManager {
private:
    static bool readLineInt64(std::ifstream& in, int64_t& val) {
        std::string line;
        if (!std::getline(in, line)) return false;
        return InputHelper::tryParseInt64(line, val);
    }

    static bool readLineInt(std::ifstream& in, int& val) {
        int64_t tmp = 0;
        if (!readLineInt64(in, tmp)) return false;
        val = static_cast<int>(tmp);
        return true;
    }

    static bool readLineDouble(std::ifstream& in, double& val) {
        std::string line;
        if (!std::getline(in, line)) return false;
        return InputHelper::tryParseDouble(line, val);
    }

public:
    static bool hasSaveFile() {
        std::ifstream in(SAVE_FILENAME);
        return in.good();
    }

    static bool saveGame(const PlayerState& ps) {
        std::ofstream out(SAVE_FILENAME);
        if (!out.is_open()) return false;

        out << "30DAYS_UK_V1\n";
        out << static_cast<int>(ps.difficulty) << "\n";
        out << ps.kos.getId() << "\n";
        out << (ps.hasMotor ? 1 : 0) << "\n";
        out << ps.fuel << "\n";
        out << static_cast<int>(ps.currentMap) << "\n";
        out << static_cast<int>(ps.currentBuilding) << "\n";
        out << (ps.ateThisStage ? 1 : 0) << "\n";
        out << (ps.droppedOut ? 1 : 0) << "\n";
        out << ps.workCount << "\n" << ps.cookCount << "\n" << ps.partyCount << "\n" << ps.hospitalCount << "\n";

        // Vitals
        out << ps.vitals.getHealth() << "\n"
            << ps.vitals.getStamina() << "\n"
            << ps.vitals.getMood() << "\n"
            << (ps.vitals.hasTakenMedicineWhileSick() ? 1 : 0) << "\n";

        // Time
        out << ps.time.getDay() << "\n"
            << static_cast<int>(ps.time.getStage()) << "\n"
            << (ps.time.hasSleptTonight() ? 1 : 0) << "\n";

        // Finance summary
        out << ps.finance.getBalance() << "\n"
            << ps.finance.getTotalIncome() << "\n"
            << ps.finance.getTotalExpense() << "\n";
        for (int i = 0; i < 5; i++) {
            out << ps.finance.getBudgetPlan(static_cast<BudgetCategory>(i)) << "\n";
        }
        for (int i = 0; i < 6; i++) {
            out << ps.finance.getActualSpent(static_cast<BudgetCategory>(i)) << "\n";
        }

        // Transactions
        out << ps.finance.getHistoryCount() << "\n";
        for (int i = 0; i < ps.finance.getHistoryCount(); i++) {
            const Transaction& tr = ps.finance.getTransaction(i);
            out << tr.day << "\n"
                << static_cast<int>(tr.stage) << "\n"
                << static_cast<int>(tr.category) << "\n"
                << tr.amount << "\n"
                << tr.description << "\n";
        }

        // Inventory
        out << ps.inventory.getCount() << "\n";
        for (int i = 0; i < ps.inventory.getCount(); i++) {
            const Item& it = ps.inventory.getAt(i);
            out << it.getName() << "\n"
                << static_cast<int>(it.getType()) << "\n"
                << it.getPrice() << "\n"
                << it.getStaminaGain() << "\n"
                << it.getMoodGain() << "\n"
                << it.getHealthGain() << "\n";
        }

        // Academic
        int flags[13];
        ps.academic.exportFlags(flags);
        for (int i = 0; i < 13; i++) out << flags[i] << "\n";
        int rDay = -1, rStage = -1;
        bool online = false;
        ps.academic.exportRollState(rDay, rStage, online);
        out << ps.academic.getEventsMissed() << "\n"
            << rDay << "\n" << rStage << "\n" << (online ? 1 : 0) << "\n";

        out << ps.academic.getTaskCount() << "\n";
        for (int i = 0; i < ps.academic.getTaskCount(); i++) {
            const TaskItem& t = ps.academic.getTask(i);
            out << t.courseName << "\n"
                << t.assignedDay << "\n"
                << t.dueDay << "\n"
                << (t.completed ? 1 : 0) << "\n"
                << (t.expired ? 1 : 0) << "\n";
        }

        return true;
    }

    static bool loadGame(PlayerState& ps) {
        std::ifstream in(SAVE_FILENAME);
        if (!in.is_open()) return false;

        std::string header;
        if (!std::getline(in, header) || header != "30DAYS_UK_V1") return false;

        ps.reset();
        int diff = 2, kosId = 1, motorFlag = 0, mapI = 0, bldI = 0, ateF = 0, dropF = 0;
        if (!readLineInt(in, diff) || !readLineInt(in, kosId) || !readLineInt(in, motorFlag)
            || !readLineDouble(in, ps.fuel) || !readLineInt(in, mapI) || !readLineInt(in, bldI)
            || !readLineInt(in, ateF) || !readLineInt(in, dropF)) return false;

        ps.difficulty = static_cast<Difficulty>(diff);
        ps.kos = KosCatalog::getKos(kosId);
        ps.hasMotor = (motorFlag != 0);
        ps.currentMap = static_cast<MapId>(mapI);
        ps.currentBuilding = static_cast<BuildingId>(bldI);
        ps.ateThisStage = (ateF != 0);
        ps.droppedOut = (dropF != 0);

        if (!readLineInt(in, ps.workCount) || !readLineInt(in, ps.cookCount)
            || !readLineInt(in, ps.partyCount) || !readLineInt(in, ps.hospitalCount)) return false;

        // Vitals
        int h = 100, s = 100, m = 100, med = 0;
        if (!readLineInt(in, h) || !readLineInt(in, s) || !readLineInt(in, m) || !readLineInt(in, med)) return false;
        ps.vitals.loadRaw(h, s, m, med != 0);

        // Time
        int d = 1, st = 0, slept = 0;
        if (!readLineInt(in, d) || !readLineInt(in, st) || !readLineInt(in, slept)) return false;
        ps.time.loadRaw(d, st, slept != 0);

        // Finance
        int64_t bal = 0, inc = 0, exp = 0;
        int64_t plan[5], actual[6];
        if (!readLineInt64(in, bal) || !readLineInt64(in, inc) || !readLineInt64(in, exp)) return false;
        for (int i = 0; i < 5; i++) if (!readLineInt64(in, plan[i])) return false;
        for (int i = 0; i < 6; i++) if (!readLineInt64(in, actual[i])) return false;
        ps.finance.loadSummaryRaw(bal, inc, exp, plan, actual);

        int trCount = 0;
        if (!readLineInt(in, trCount)) return false;
        for (int i = 0; i < trCount; i++) {
            int td = 1, tst = 0, tcat = 0;
            int64_t tamt = 0;
            std::string tdesc;
            if (!readLineInt(in, td) || !readLineInt(in, tst) || !readLineInt(in, tcat)
                || !readLineInt64(in, tamt) || !std::getline(in, tdesc)) return false;
            ps.finance.recordTransaction(td, static_cast<TimeStage>(tst), tdesc, static_cast<BudgetCategory>(tcat), tamt);
        }

        // Inventory
        int invCount = 0;
        if (!readLineInt(in, invCount)) return false;
        for (int i = 0; i < invCount; i++) {
            std::string iname;
            int itype = 0, istam = 0, imood = 0, ihp = 0;
            int64_t iprice = 0;
            if (!std::getline(in, iname) || !readLineInt(in, itype) || !readLineInt64(in, iprice)
                || !readLineInt(in, istam) || !readLineInt(in, imood) || !readLineInt(in, ihp)) return false;
            ps.inventory.addItem(Item(iname, static_cast<ItemType>(itype), iprice, istam, imood, ihp));
        }

        // Academic
        int flags[13];
        for (int i = 0; i < 13; i++) if (!readLineInt(in, flags[i])) return false;
        int evMissed = 0, rDay = -1, rStage = -1, onlineF = 0;
        if (!readLineInt(in, evMissed) || !readLineInt(in, rDay)
            || !readLineInt(in, rStage) || !readLineInt(in, onlineF)) return false;
        ps.academic.importFlags(flags, evMissed, rDay, rStage, onlineF != 0);

        int tCount = 0;
        if (!readLineInt(in, tCount)) return false;
        for (int i = 0; i < tCount; i++) {
            TaskItem t;
            int comp = 0, ex = 0;
            if (!std::getline(in, t.courseName) || !readLineInt(in, t.assignedDay)
                || !readLineInt(in, t.dueDay) || !readLineInt(in, comp) || !readLineInt(in, ex)) return false;
            t.completed = (comp != 0);
            t.expired = (ex != 0);
            ps.academic.addLoadedTask(t);
        }

        return true;
    }
};

// ============================================================================
// 14. UI VIEW (SRP: Tampilan Terminal, HUD, Menu, Laporan & Statistik Akhir)
// ============================================================================
class UIView {
public:
    static void printDivider() {
        std::cout << "==================================================================\n";
    }

    static void printThinDivider() {
        std::cout << "------------------------------------------------------------------\n";
    }

    static void showMainMenu() {
        printDivider();
        std::cout << "            30 DAYS IN UK (UNESA KETINTANG)\n";
        std::cout << "      Simulasi Bertahan Hidup 30 Hari sebagai Maba UNESA\n";
        printDivider();
        std::cout << "1. Start New Game\n";
        std::cout << "2. Load Game" << (SaveManager::hasSaveFile() ? " [Tersedia]" : " [Kosong]") << "\n";
        std::cout << "3. Credit\n";
        std::cout << "4. Exit\n";
        printThinDivider();
    }

    static void showCredits() {
        printDivider();
        std::cout << "                           CREDIT\n";
        printDivider();
        std::cout << "Judul Game   : 30 Days in UK (UNESA Ketintang)\n";
        std::cout << "Genre        : Terminal Life Simulation (C++ OOP + SRP)\n";
        std::cout << "Konsep       : Bertahan hidup 30 hari sebagai Maba UNESA Ketintang\n";
        std::cout << "Fitur Utama  : Manajemen Health/Stamina/Mood, Anggaran Keuangan,\n";
        std::cout << "               Kos & Transportasi, Event Kampus, Matkul & Auto-Save\n";
        printDivider();
        InputHelper::pause();
    }

    static void showHUD(const PlayerState& ps, const ActiveEventInfo& ev) {
        std::cout << "\n";
        printDivider();
        // Pojok kiri atas: Hari, Tahap Waktu, Map & Bangunan
        std::cout << "Hari ke-" << ps.time.getDay() << " (" << FormatHelper::dayOfWeekName(ps.time.getDay()) << "), "
                  << FormatHelper::stageName(ps.time.getStage()) << ", "
                  << FormatHelper::buildingName(ps.currentBuilding)
                  << " [Map: " << FormatHelper::mapName(ps.currentMap) << "]\n";
        printThinDivider();
        std::cout << "Health  : " << FormatHelper::formatBar(ps.vitals.getHealth(), 100)
                  << " (" << ps.vitals.getHealthStageName() << " / " << ps.vitals.getStaminaEfficiencyName() << ")\n";
        std::cout << "Stamina : " << FormatHelper::formatBar(ps.vitals.getStamina(), 100)
                  << (ps.vitals.isHungry() ? " [LAPAR!]" : "") << "\n";
        std::cout << "Mood    : " << FormatHelper::formatBar(ps.vitals.getMood(), 100)
                  << " (" << ps.vitals.getMoodStageName() << ")\n";
        std::cout << "Uang    : " << FormatHelper::formatRupiah(ps.finance.getBalance())
                  << " | Tas: " << ps.inventory.getCount() << "/" << MAX_INVENTORY
                  << " | Tugas Aktif: " << ps.academic.countPendingTasks();
        if (ps.hasMotor) {
            std::cout << " | Bensin: " << FormatHelper::formatFuel(ps.fuel);
        }
        std::cout << "\n";

        if (ev.hasEvent) {
            std::cout << ">> JADWAL SAAT INI: " << ev.title;
            if (!ev.isCampusEvent) {
                std::cout << (ev.isOnline ? " [DARING - Bisa dari mana saja]" : " [LURING - Wajib di Kelas Kampus]");
            } else {
                std::cout << " [Wajib di Kampus - Kelas]";
            }
            std::cout << "\n";
        }
        printThinDivider();
    }

    static void showInventory(const PlayerState& ps) {
        printDivider();
        std::cout << "INVENTARIS (" << ps.inventory.getCount() << "/" << MAX_INVENTORY << " item)\n";
        printThinDivider();
        if (ps.inventory.getCount() == 0) {
            std::cout << "  (Inventaris kosong)\n";
        } else {
            for (int i = 0; i < ps.inventory.getCount(); i++) {
                const Item& it = ps.inventory.getAt(i);
                std::cout << "  " << (i + 1) << ". " << it.getName()
                          << " [" << FormatHelper::itemTypeName(it.getType()) << "] -> ";
                if (it.getStaminaGain() > 0) std::cout << "Stamina +" << it.getStaminaGain() << " ";
                if (it.getMoodGain() > 0)    std::cout << "Mood +" << it.getMoodGain() << " ";
                if (it.getHealthGain() > 0)  std::cout << "Health +" << it.getHealthGain() << " ";
                std::cout << "\n";
            }
        }
        printDivider();
        InputHelper::pause();
    }

    static void showFinanceReport(const PlayerState& ps) {
        printDivider();
        std::cout << "CATATAN KEUANGAN & EVALUASI ANGGARAN\n";
        printThinDivider();
        std::cout << "Saldo Saat Ini     : " << FormatHelper::formatRupiah(ps.finance.getBalance()) << "\n";
        std::cout << "Total Pemasukan    : " << FormatHelper::formatRupiah(ps.finance.getTotalIncome()) << "\n";
        std::cout << "Total Pengeluaran  : " << FormatHelper::formatRupiah(ps.finance.getTotalExpense()) << "\n";
        printThinDivider();
        std::cout << "Perbandingan Rancangan Anggaran vs Realisasi:\n";
        for (int i = 0; i < 5; i++) {
            BudgetCategory cat = static_cast<BudgetCategory>(i);
            int64_t plan = ps.finance.getBudgetPlan(cat);
            int64_t real = (cat == BudgetCategory::TABUNGAN) ? ps.finance.getBalance() : ps.finance.getActualSpent(cat);
            std::cout << "  - " << FormatHelper::categoryName(cat, ps.hasMotor) << "\n"
                      << "      Rencana   : " << FormatHelper::formatRupiah(plan) << "\n"
                      << "      Realisasi : " << FormatHelper::formatRupiah(real);
            if (cat != BudgetCategory::TABUNGAN && real > plan) {
                std::cout << " [OVER BUDGET +" << FormatHelper::formatRupiah(real - plan) << "]";
            }
            std::cout << "\n";
        }
        std::cout << "  - Pengeluaran Lainnya (Kos/Token/Obat/Party): "
                  << FormatHelper::formatRupiah(ps.finance.getActualSpent(BudgetCategory::LAINNYA)) << "\n";
        printThinDivider();
        std::cout << "Riwayat Transaksi Terakhir (maks 15 terbaru):\n";
        int total = ps.finance.getHistoryCount();
        if (total == 0) {
            std::cout << "  (Belum ada transaksi)\n";
        } else {
            int start = (total > 15) ? (total - 15) : 0;
            for (int i = start; i < total; i++) {
                const Transaction& tr = ps.finance.getTransaction(i);
                std::cout << "  [H" << tr.day << " " << FormatHelper::stageName(tr.stage) << "] "
                          << (tr.amount >= 0 ? "+" : "") << FormatHelper::formatRupiah(tr.amount)
                          << " | " << tr.description << "\n";
            }
        }
        printDivider();
        InputHelper::pause();
    }

    static void showSchedule(const PlayerState& ps) {
        printDivider();
        std::cout << "JADWAL KULIAH & DAFTAR TUGAS\n";
        printThinDivider();
        if (!ps.academic.isJadwalUnlocked()) {
            std::cout << "  [!] Jadwal matkul baru akan diumumkan setelah PKKMB FT selesai (Hari ke-7)!\n";
            std::cout << "\n  Agenda Awal Maba:\n";
            std::cout << "   - Hari ke-1     : Pengambilan Jas Almamater (Kampus)\n";
            std::cout << "   - Hari ke-3 - 4 : PKKMB Universitas (Kampus)\n";
            std::cout << "   - Hari ke-5 - 7 : PKKMB FT (Kampus)\n";
        } else {
            std::cout << "Jadwal Mata Kuliah Mingguan (40% Daring / 60% Luring):\n";
            std::cout << "  - Senin  (Sore)        : Agama\n";
            std::cout << "  - Selasa (Pagi)        : Arsitektur dan Organisasi Komputer\n";
            std::cout << "  - Rabu   (Pagi, Siang) : Pemrograman Dasar (Pagi), Etika Profesi (Siang)\n";
            std::cout << "  - Kamis  (Pagi, Sore)  : Aljabar Linier (Pagi), Interaksi Manusia dengan Komputer (Sore)\n";
            std::cout << "  - Jumat  (Siang)       : Matematika\n";
            std::cout << "  - Sabtu  (Rutin)       : OSJUR (Kampus)\n";
            std::cout << "  - Hari ke-15 - 17      : UKM Expo (UNESA Lidah Wetan)\n";
        }
        printThinDivider();
        std::cout << "Daftar Tugas Aktif:\n";
        int idxList[MAX_TASKS];
        int pending = ps.academic.getPendingTaskIndices(idxList);
        if (pending == 0) {
            std::cout << "  (Tidak ada tugas yang belum selesai)\n";
        } else {
            for (int i = 0; i < pending; i++) {
                const TaskItem& t = ps.academic.getTask(idxList[i]);
                std::cout << "  " << (i + 1) << ". " << t.courseName
                          << " (Tenggat: Hari ke-" << t.dueDay << ")\n";
            }
        }
        printDivider();
        InputHelper::pause();
    }

    static void showFinalStatistics(const PlayerState& ps) {
        std::cout << "\n";
        printDivider();
        if (ps.droppedOut) {
            std::cout << "        GAME OVER - KAMU MENINGGALKAN PERKULIAHAN\n";
            std::cout << "   Mood depresi membuatmu memutuskan mundur di Hari ke-" << ps.time.getDay() << ".\n";
        } else {
            std::cout << "       SELAMAT! KAMU BERTAHAN 30 HARI DI UNESA KETINTANG!\n";
        }
        printDivider();
        std::cout << "Mode Permainan       : " << FormatHelper::difficultyName(ps.difficulty) << "\n";
        std::cout << "Kos Pilihan          : " << ps.kos.getName() << "\n";
        std::cout << "Status Akhir         : Health " << ps.vitals.getHealth()
                  << " | Stamina " << ps.vitals.getStamina()
                  << " | Mood " << ps.vitals.getMood() << "\n";
        printThinDivider();
        std::cout << "STATISTIK AKADEMIK:\n";
        std::cout << "  Kuliah Diikuti     : " << ps.academic.getClassesAttended() << " sesi\n";
        std::cout << "  Event Kampus Ikut  : " << ps.academic.getCampusEventsAttended() << " event\n";
        std::cout << "  Event Terlewat     : " << ps.academic.getEventsMissed() << " event\n";
        std::cout << "  Tugas Selesai      : " << ps.academic.getTasksCompleted() << "\n";
        std::cout << "  Tugas Terlewat     : " << ps.academic.getTasksMissed() << "\n";
        printThinDivider();
        std::cout << "STATISTIK KEHIDUPAN & KEUANGAN:\n";
        std::cout << "  Saldo Akhir        : " << FormatHelper::formatRupiah(ps.finance.getBalance()) << "\n";
        std::cout << "  Target Tabungan    : " << FormatHelper::formatRupiah(ps.finance.getBudgetPlan(BudgetCategory::TABUNGAN)) << "\n";
        std::cout << "  Total Pemasukan    : " << FormatHelper::formatRupiah(ps.finance.getTotalIncome()) << "\n";
        std::cout << "  Total Pengeluaran  : " << FormatHelper::formatRupiah(ps.finance.getTotalExpense()) << "\n";
        std::cout << "  Frekuensi Kerja    : " << ps.workCount << "x\n";
        std::cout << "  Frekuensi Masak    : " << ps.cookCount << "x\n";
        std::cout << "  Frekuensi Party    : " << ps.partyCount << "x\n";
        std::cout << "  Masuk Rumah Sakit  : " << ps.hospitalCount << "x\n";
        printDivider();
        InputHelper::pause();
    }
};

// ============================================================================
// 15. TRANSPORT SERVICE (SRP: Memilih Tujuan, Bangunan, & Menjalankan Transport)
// ============================================================================
class TransportService {
private:
    MotorTransport motorMode;
    GojekTransport gojekMode;
    WalkTransport walkMode;

public:
    bool moveInsideOrAcrossMap(PlayerState& ps, bool& outMustOrderKopken) {
        outMustOrderKopken = false;
        UIView::printThinDivider();
        std::cout << "PINDAH LOKASI:\n";
        std::cout << "1. Pindah Bangunan di Map " << FormatHelper::mapName(ps.currentMap) << "\n";
        std::cout << "2. Pindah ke Map Utama lain (Kos <-> Kampus <-> Kopken <-> The Helens)\n";
        std::cout << "0. Batal\n";
        int mode = InputHelper::readIntRange("Pilih: ", 0, 2);
        if (mode == 0) return false;

        if (mode == 1) {
            BuildingId blds[6];
            int n = WorldMap::getBuildingsInMap(ps.currentMap, ps.kos.getHasKitchen(), blds);
            if (n <= 1) {
                std::cout << "  [i] Hanya ada 1 bangunan di Map ini.\n";
                return false;
            }
            for (int i = 0; i < n; i++) {
                std::cout << "  " << (i + 1) << ". " << FormatHelper::buildingName(blds[i])
                          << (blds[i] == ps.currentBuilding ? " (Saat ini)" : "") << "\n";
            }
            std::cout << "  0. Batal\n";
            int pick = InputHelper::readIntRange("Pilih bangunan: ", 0, n);
            if (pick == 0) return false;
            ps.currentBuilding = blds[pick - 1];
            std::cout << "  -> Kamu sekarang berada di " << FormatHelper::buildingName(ps.currentBuilding) << ".\n";
            return true;
        }

        // Pindah antar Map utama
        std::cout << "\nPilih Map Tujuan:\n";
        for (int i = 0; i < 4; i++) {
            MapId m = static_cast<MapId>(i);
            std::cout << "  " << (i + 1) << ". " << FormatHelper::mapName(m)
                      << (m == ps.currentMap ? " (Saat ini)" : "") << "\n";
        }
        std::cout << "  0. Batal\n";
        int targetChoice = InputHelper::readIntRange("Tujuan: ", 0, 4);
        if (targetChoice == 0) return false;
        MapId targetMap = static_cast<MapId>(targetChoice - 1);
        if (targetMap == ps.currentMap) {
            std::cout << "  [i] Kamu sudah berada di Map " << FormatHelper::mapName(targetMap) << ".\n";
            return false;
        }

        DistanceLevel segs[4];
        int segCount = WorldMap::getRouteSegments(ps.currentMap, targetMap, ps.kos.getDistanceToCampus(), segs);

        std::cout << "\nRute: " << FormatHelper::mapName(ps.currentMap) << " -> " << FormatHelper::mapName(targetMap)
                  << " (" << segCount << " segmen)\n";

        const TransportMode* options[3];
        int optCount = 0;
        if (ps.hasMotor) options[optCount++] = &motorMode;
        options[optCount++] = &gojekMode;
        options[optCount++] = &walkMode;

        for (int i = 0; i < optCount; i++) {
            std::cout << "  " << (i + 1) << ". " << options[i]->getName()
                      << " (" << options[i]->describeCost(segs, segCount, ps.vitals) << ")\n";
        }
        std::cout << "  0. Batal\n";

        int tPick = InputHelper::readIntRange("Pilih transportasi: ", 0, optCount);
        if (tPick == 0) return false;

        TravelContext ctx{ ps.vitals, ps.finance, ps.hasMotor, ps.fuel, ps.time.getDay(), ps.time.getStage(), ps.currentMap, targetMap };
        if (!options[tPick - 1]->execute(segs, segCount, ctx)) {
            return false;
        }

        if (targetMap == MapId::KOPKEN) {
            outMustOrderKopken = true;
        }

        ps.currentMap = targetMap;
        ps.currentBuilding = WorldMap::getDefaultBuilding(targetMap);
        return true;
    }
};

// ============================================================================
// 16. ACTIVITY CONTROLLER (SRP: Eksekusi Seluruh Aktivitas Gameplay)
// ============================================================================
class ActivityController {
private:
    RandomGenerator& rng;
    TransportService transportService;

    void advanceTimeWithSideEffects(PlayerState& ps, int stages, bool isSleep) {
        for (int i = 0; i < stages; i++) {
            int prevDay = ps.time.getDay();
            bool missedSleep = false;
            bool dayChanged = ps.time.advanceOneStage(isSleep, missedSleep);
            ps.ateThisStage = false;

            if (missedSleep) {
                std::cout << "\n  [!] Kamu melewatkan waktu malam tanpa tidur! Health -15, Stamina -10.\n";
                ps.vitals.applyRawDelta(-15, -10, 0);
            }
            if (dayChanged && !ps.time.isFinished()) {
                ps.vitals.onNewDayMedicineRecovery();
                ps.academic.onDayChanged(prevDay, ps.time.getDay(), ps.vitals);

                // Peluang meninggalkan perkuliahan jika depresi (Mood 0-30)
                if (ps.vitals.isDepressed() && rng.chance(15)) {
                    std::cout << "\n  [!!!] Mood kamu sedang DEPRESI berat! Kamu merasa tidak kuat melanjutkan kuliah...\n";
                    if (InputHelper::readYesNo("  Apakah kamu menyerah dan meninggalkan perkuliahan? (y/n): ")) {
                        ps.droppedOut = true;
                        return;
                    } else {
                        std::cout << "  -> Kamu mencoba bertahan sedikit lagi. Segera cari hiburan atau jajan!\n";
                    }
                }
            }

            // Cek jika Health menyentuh 0 -> otomatis masuk Rumah Sakit
            if (ps.vitals.getHealth() <= 0 && !ps.time.isFinished()) {
                triggerEmergencyHospital(ps);
            }

            // Auto-save setiap 1 tahap waktu terlewat
            SaveManager::saveGame(ps);
            if (ps.time.isFinished()) break;
        }
    }

    void triggerEmergencyHospital(PlayerState& ps) {
        ps.hospitalCount++;
        std::cout << "\n  [!!!] HEALTH MENCAPAI 0! Kamu pingsan dan dilarikan ke Rumah Sakit!\n";
        int64_t fee = 50000;
        if (ps.finance.canAfford(fee)) {
            ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Biaya Rawat Darurat RS", BudgetCategory::LAINNYA, fee);
            std::cout << "  -> Biaya pengobatan: " << FormatHelper::formatRupiah(fee) << ".\n";
        } else {
            std::cout << "  -> Ditanggung BPJS/bantuan kampus karena saldo tidak cukup.\n";
        }
        ps.vitals.applyRawDelta(55, 45, -5);
        ps.currentMap = MapId::KOS;
        ps.currentBuilding = BuildingId::KAMAR_KOS;
        std::cout << "  -> Kamu dipulangkan ke Kamar Kos dalam keadaan membaik.\n";
    }

    bool buyFromMenu(PlayerState& ps, const std::string& shopTitle, const Item menu[10], int count,
                     BudgetCategory defaultCat, bool forceOnePurchase) {
        while (true) {
            UIView::printThinDivider();
            std::cout << shopTitle << " | Saldo: " << FormatHelper::formatRupiah(ps.finance.getBalance())
                      << " | Tas: " << ps.inventory.getCount() << "/" << MAX_INVENTORY << "\n";
            for (int i = 0; i < count; i++) {
                std::cout << "  " << (i + 1) << ". " << menu[i].getName()
                          << " - " << FormatHelper::formatRupiah(menu[i].getPrice()) << " (";
                if (menu[i].getStaminaGain() > 0) std::cout << "Stamina +" << menu[i].getStaminaGain() << " ";
                if (menu[i].getMoodGain() > 0)    std::cout << "Mood +" << menu[i].getMoodGain() << " ";
                if (menu[i].getHealthGain() > 0)  std::cout << "Health +" << menu[i].getHealthGain();
                std::cout << ")\n";
            }
            std::cout << "  0. " << (forceOnePurchase ? "Batal masuk Kopken" : "Kembali") << "\n";

            int pick = InputHelper::readIntRange("Pilih item: ", 0, count);
            if (pick == 0) return false;

            const Item& chosen = menu[pick - 1];
            if (ps.inventory.isFull()) {
                std::cout << "  [!] Inventaris penuh (maks 20 item)! Konsumsi item dulu.\n";
                return false;
            }
            BudgetCategory cat = defaultCat;
            if (chosen.getType() == ItemType::OBAT) cat = BudgetCategory::LAINNYA;
            else if (chosen.getType() == ItemType::JAJAN) cat = BudgetCategory::JAJAN;
            else if (chosen.getType() == ItemType::MAKANAN) cat = BudgetCategory::MAKAN;

            if (!ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Beli " + chosen.getName(), cat, chosen.getPrice())) {
                std::cout << "  [!] Uang tidak cukup!\n";
                continue;
            }
            ps.inventory.addItem(chosen);
            std::cout << "  [+] Berhasil membeli " << chosen.getName() << " dan disimpan ke Inventaris!\n";
            return true;
        }
    }

public:
    explicit ActivityController(RandomGenerator& randomGen) : rng(randomGen) {}

    void doEat(PlayerState& ps) {
        if (ps.ateThisStage) {
            std::cout << "  [!] Kamu sudah makan pada tahap waktu ini (maks 1x per tahap waktu).\n";
            return;
        }
        if (ps.vitals.getStamina() > 90) {
            std::cout << "  [!] Kamu masih kenyang (Stamina > 90). Tidak bisa makan sekarang.\n";
            return;
        }
        int indices[MAX_INVENTORY];
        int found = ps.inventory.getIndicesByType(ItemType::MAKANAN, indices);
        if (found == 0) {
            std::cout << "  [!] Kamu tidak punya item Makanan di Inventaris. Beli di Warteg/Food Court atau masak dulu.\n";
            return;
        }
        std::cout << "\nPilih Makanan untuk dimakan:\n";
        for (int i = 0; i < found; i++) {
            const Item& it = ps.inventory.getAt(indices[i]);
            std::cout << "  " << (i + 1) << ". " << it.getName() << " (Stamina +" << it.getStaminaGain() << ")\n";
        }
        std::cout << "  0. Batal\n";
        int pick = InputHelper::readIntRange("Pilih: ", 0, found);
        if (pick == 0) return;

        Item eaten = ps.inventory.getAt(indices[pick - 1]);
        ps.inventory.removeAt(indices[pick - 1]);
        ps.vitals.applyRawDelta(eaten.getHealthGain(), eaten.getStaminaGain(), eaten.getMoodGain());
        ps.ateThisStage = true;
        std::cout << "  [+] Kamu makan " << eaten.getName() << "! Stamina +" << eaten.getStaminaGain() << ".\n";
    }

    void doSnack(PlayerState& ps) {
        int indices[MAX_INVENTORY];
        int found = ps.inventory.getIndicesByType(ItemType::JAJAN, indices);
        if (found == 0) {
            std::cout << "  [!] Kamu tidak punya item Jajan di Inventaris.\n";
            return;
        }
        std::cout << "\nPilih Jajan untuk dinikmati:\n";
        for (int i = 0; i < found; i++) {
            const Item& it = ps.inventory.getAt(indices[i]);
            std::cout << "  " << (i + 1) << ". " << it.getName()
                      << " (Mood +" << it.getMoodGain()
                      << (it.getStaminaGain() > 0 ? ", Stamina +" + std::to_string(it.getStaminaGain()) : "") << ")\n";
        }
        std::cout << "  0. Batal\n";
        int pick = InputHelper::readIntRange("Pilih: ", 0, found);
        if (pick == 0) return;

        Item snack = ps.inventory.getAt(indices[pick - 1]);
        ps.inventory.removeAt(indices[pick - 1]);
        ps.vitals.applyRawDelta(snack.getHealthGain(), snack.getStaminaGain(), snack.getMoodGain());
        std::cout << "  [+] Nikmat! Kamu menikmati " << snack.getName()
                  << " (Mood +" << snack.getMoodGain()
                  << (snack.getStaminaGain() > 0 ? ", Stamina +" + std::to_string(snack.getStaminaGain()) : "") << ").\n";
    }

    void doMedicine(PlayerState& ps) {
        if (ps.vitals.getHealth() > 50) {
            std::cout << "  [i] Kondisimu masih Sehat (Health > 50). Obat hanya untuk kondisi Lesu/Sakit.\n";
            return;
        }
        int indices[MAX_INVENTORY];
        int found = ps.inventory.getIndicesByType(ItemType::OBAT, indices);
        if (found == 0) {
            std::cout << "  [!] Tidak ada Obat di Inventaris. Beli di Minimarket dulu.\n";
            return;
        }
        Item med = ps.inventory.getAt(indices[0]);
        ps.inventory.removeAt(indices[0]);
        ps.vitals.applyMedicine(med.getHealthGain());
    }

    void doHospitalVisit(PlayerState& ps) {
        std::cout << "\nKamu pergi berobat ke Rumah Sakit terdekat (Biaya Rp50.000, melewati 2 tahap waktu).\n";
        if (!InputHelper::readYesNo("Lanjut berobat? (y/n): ")) return;
        if (ps.finance.canAfford(50000)) {
            ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Berobat ke Rumah Sakit", BudgetCategory::LAINNYA, 50000);
        } else {
            std::cout << "  [i] Biaya dibantu BPJS mahasiswa karena saldo tidak cukup.\n";
        }
        ps.hospitalCount++;
        ps.vitals.applyRawDelta(45, 35, 5);
        std::cout << "  [+] Selesai berobat! Health +45, Stamina +35, Mood +5.\n";
        advanceTimeWithSideEffects(ps, 2, false);
    }

    void doCook(PlayerState& ps) {
        std::string reason;
        if (!ps.vitals.canAffordActivity(10, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }
        Item menu[10];
        int count = ShopCatalog::getCookingMenu(menu);
        UIView::printThinDivider();
        std::cout << "DAPUR KOS - PILIH MENU MASAKAN (-10 Stamina dasar):\n";
        for (int i = 0; i < count; i++) {
            std::cout << "  " << (i + 1) << ". " << menu[i].getName()
                      << " - " << FormatHelper::formatRupiah(menu[i].getPrice())
                      << " (Stamina +" << menu[i].getStaminaGain() << ")\n";
        }
        std::cout << "  0. Batal\n";
        int pick = InputHelper::readIntRange("Pilih masakan: ", 0, count);
        if (pick == 0) return;

        const Item& dish = menu[pick - 1];
        if (!ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Masak " + dish.getName(), BudgetCategory::MAKAN, dish.getPrice())) {
            std::cout << "  [!] Uang tidak cukup untuk membeli bahan masakan.\n";
            return;
        }
        ps.cookCount++;
        ps.vitals.applyActivityDrain(0, 10, 0, true);
        std::cout << "  [+] Selesai memasak " << dish.getName() << "!\n";

        std::cout << "  1. Langsung dimakan sekarang\n";
        std::cout << "  2. Simpan ke Inventaris\n";
        int choice = InputHelper::readIntRange("Pilih: ", 1, 2);
        if (choice == 1) {
            if (ps.ateThisStage || ps.vitals.getStamina() > 90) {
                std::cout << "  [i] Tidak bisa makan saat ini (sudah makan/stamina > 90). Disimpan ke Inventaris.\n";
                if (!ps.inventory.addItem(dish)) {
                    std::cout << "  [!] Inventaris penuh, masakan terpaksa dibagikan ke teman kos.\n";
                }
            } else {
                ps.vitals.applyRawDelta(0, dish.getStaminaGain(), 0);
                ps.ateThisStage = true;
                std::cout << "  [+] Kamu menyantap " << dish.getName() << " hangat! Stamina +" << dish.getStaminaGain() << ".\n";
            }
        } else {
            if (ps.inventory.addItem(dish)) {
                std::cout << "  [+] " << dish.getName() << " disimpan ke Inventaris.\n";
            } else {
                std::cout << "  [!] Inventaris penuh (20/20)! Masakan dibagikan ke teman kos.\n";
            }
        }
    }

    void doShop(PlayerState& ps) {
        Item menu[10];
        if (ps.currentBuilding == BuildingId::MINIMARKET_KOS || ps.currentBuilding == BuildingId::MINIMARKET_KAMPUS) {
            int n = ShopCatalog::getMinimarketItems(menu);
            buyFromMenu(ps, "MINIMARKET (INDOMARET)", menu, n, BudgetCategory::JAJAN, false);
        } else if (ps.currentBuilding == BuildingId::WARTEG_KOS) {
            int n = ShopCatalog::getWartegItems(menu);
            buyFromMenu(ps, "WARTEG KOS", menu, n, BudgetCategory::MAKAN, false);
        } else if (ps.currentBuilding == BuildingId::KOPKEN || ps.currentBuilding == BuildingId::KAFE) {
            int n = ShopCatalog::getKopkenItems(menu);
            std::string title = (ps.currentBuilding == BuildingId::KOPKEN) ? "KOPI KENANGAN (KOPKEN)" : "KAFE KAMPUS";
            buyFromMenu(ps, title, menu, n, BudgetCategory::JAJAN, false);
        } else if (ps.currentBuilding == BuildingId::FOOD_COURT) {
            std::cout << "\nFOOD COURT KAMPUS - Pilih Warung:\n";
            std::cout << "  1. Warung Bakso\n";
            std::cout << "  2. Penjual Jus\n";
            std::cout << "  3. Penyetan\n";
            std::cout << "  4. Warteg\n";
            std::cout << "  0. Batal\n";
            int w = InputHelper::readIntRange("Pilih warung: ", 0, 4);
            if (w == 1) buyFromMenu(ps, "WARUNG BAKSO", menu, ShopCatalog::getBaksoItems(menu), BudgetCategory::MAKAN, false);
            else if (w == 2) buyFromMenu(ps, "PENJUAL JUS", menu, ShopCatalog::getJusItems(menu), BudgetCategory::JAJAN, false);
            else if (w == 3) buyFromMenu(ps, "PENYETAN", menu, ShopCatalog::getPenyetanItems(menu), BudgetCategory::MAKAN, false);
            else if (w == 4) buyFromMenu(ps, "WARTEG FOOD COURT", menu, ShopCatalog::getWartegItems(menu), BudgetCategory::MAKAN, false);
        }
    }

    void doAssignment(PlayerState& ps) {
        int idxList[MAX_TASKS];
        int pending = ps.academic.getPendingTaskIndices(idxList);
        if (pending == 0) {
            std::cout << "  [i] Tidak ada tugas yang perlu dikerjakan saat ini.\n";
            return;
        }

        int m = ps.vitals.getMood();
        int baseH = 10, baseS = 20, baseM = 20, stageSkip = 1, failChance = 0;
        if (m >= 70) { baseS = 20; baseM = 20; stageSkip = 1; failChance = 0; }
        else if (m >= 50) { baseS = 25; baseM = 25; stageSkip = 1; failChance = 0; }
        else if (m >= 31) { baseS = 30; baseM = 30; stageSkip = 1; failChance = 25; }
        else { baseS = 35; baseM = 35; stageSkip = 2; failChance = 50; }

        std::string reason;
        if (!ps.vitals.canAffordActivity(baseS, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }

        std::cout << "\nPilih Tugas yang akan dikerjakan (Melewati " << stageSkip << " tahap waktu):\n";
        for (int i = 0; i < pending; i++) {
            const TaskItem& t = ps.academic.getTask(idxList[i]);
            std::cout << "  " << (i + 1) << ". " << t.courseName << " (Tenggat Hari ke-" << t.dueDay << ")\n";
        }
        std::cout << "  0. Batal\n";
        int pick = InputHelper::readIntRange("Pilih tugas: ", 0, pending);
        if (pick == 0) return;

        ps.vitals.applyActivityDrain(baseH, baseS, baseM, true);

        // Pengaruh Wifi Kos jika nugas di Kamar Kos
        if (ps.currentBuilding == BuildingId::KAMAR_KOS && !ps.kos.hasFastWifi() && rng.chance(40)) {
            ps.vitals.applyRawDelta(0, 0, -5);
            std::cout << "  [!] Wifi kos sedang lemot! Bikin kesel saat nugas (Mood -5).\n";
        }

        if (failChance > 0 && rng.chance(failChance)) {
            std::cout << "  [!] Karena kondisi mood (" << ps.vitals.getMoodStageName()
                      << "), kamu kehilangan fokus dan tugas belum selesai!\n";
        } else {
            int taskIdx = idxList[pick - 1];
            ps.academic.completeTaskAt(taskIdx);
            std::cout << "  [+] Mantap! Tugas " << ps.academic.getTask(taskIdx).courseName << " selesai!\n";
        }

        advanceTimeWithSideEffects(ps, stageSkip, false);
    }

    void doAttendClassOrEvent(PlayerState& ps) {
        ActiveEventInfo ev = ps.academic.inspectCurrentEvent(ps.time.getDay(), ps.time.getStage(), rng);
        if (!ev.hasEvent) {
            std::cout << "  [i] Tidak ada jadwal kuliah atau event kampus pada tahap waktu ini.\n";
            return;
        }

        if (ev.requiresCampus && ps.currentBuilding != BuildingId::KELAS) {
            std::cout << "  [!] " << ev.title << " wajib dilaksanakan secara LURING di Map Kampus -> Kelas!\n";
            return;
        }

        // Opsi khusus saat memulai PKKMB FT (buat atribut sendiri vs joki)
        int extraStamina = 0;
        if (ev.isCampusEvent && ps.time.getDay() >= 5 && ps.time.getDay() <= 7 && !ps.academic.isPkkmbFtAttrDecided()) {
            std::cout << "\n[PKKMB FT] Sebelum mulai, kamu harus menyiapkan atribut PKKMB FT:\n";
            std::cout << "  1. Buat atribut sendiri (Gratis, tambahan -15 stamina dasar)\n";
            std::cout << "  2. Sewa joki atribut (Bayar Rp75.000, hemat tenaga)\n";
            int opt = InputHelper::readIntRange("Pilih: ", 1, 2);
            if (opt == 2) {
                if (ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Joki Atribut PKKMB FT", BudgetCategory::KULIAH, 75000)) {
                    std::cout << "  -> Atribut beres pakai jasa joki (Rp75.000)!\n";
                } else {
                    std::cout << "  [!] Saldo tidak cukup untuk joki! Kamu terpaksa membuat atribut sendiri.\n";
                    extraStamina = 15;
                }
            } else {
                extraStamina = 15;
                std::cout << "  -> Kamu begadang merakit atribut PKKMB FT sendiri.\n";
            }
            ps.academic.markPkkmbFtAttrDecided();
        }

        std::string reason;
        if (!ps.vitals.canAffordActivity(ev.baseStamina + extraStamina, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }

        std::cout << "\n-> Mengikuti " << ev.title << (ev.isOnline ? " (Daring)" : " (Luring)") << "...\n";

        if (ev.baseMood < 0) {
            // Event yang menambah mood (UKM Expo di UNESA Lidah Wetan)
            ps.vitals.applyActivityDrain(ev.baseHealth, ev.baseStamina + extraStamina, 0, true);
            ps.vitals.applyRawDelta(0, 0, -ev.baseMood);
            std::cout << "  [+] Seru sekali di UKM Expo Lidah Wetan! Mood +" << (-ev.baseMood) << ".\n";
        } else {
            ps.vitals.applyActivityDrain(ev.baseHealth, ev.baseStamina + extraStamina, ev.baseMood, true);
        }

        // Cek Wifi lemot jika kuliah daring di kos
        if (!ev.isCampusEvent && ev.isOnline && ps.currentBuilding == BuildingId::KAMAR_KOS
            && !ps.kos.hasFastWifi() && rng.chance(35)) {
            ps.vitals.applyRawDelta(0, 0, -5);
            std::cout << "  [!] Sinyal Zoom putus-putus karena Wifi kos lemot (Mood -5).\n";
        }

        ps.academic.markEventCompleted(ps.time.getDay(), ps.time.getStage(), ev);
        advanceTimeWithSideEffects(ps, 1, false);
    }

    void doSleep(PlayerState& ps) {
        ps.time.markSleptTonight();
        ps.vitals.applySleep(ps.kos.getHasAC());
        advanceTimeWithSideEffects(ps, 1, true);
    }

    void doShower(PlayerState& ps) {
        if (ps.kos.hasPrivateBathroom()) {
            ps.vitals.applyRawDelta(2, 0, 5);
            std::cout << "  [+] Mandi cepat & segar di kamar mandi dalam! Health +2, Mood +5.\n";
        } else {
            if (rng.chance(40)) {
                ps.vitals.applyRawDelta(0, 0, -3);
                std::cout << "  [!] Kamar mandi luar sedang dipakai anak kos lain! Kamu kesal menunggu (Mood -3).\n";
            } else {
                ps.vitals.applyRawDelta(2, 0, 4);
                std::cout << "  [+] Kamar mandi luar kosong, kamu bisa mandi dengan lancar! Health +2, Mood +4.\n";
            }
        }
    }

    void doParty(PlayerState& ps) {
        std::string reason;
        if (!ps.vitals.canAffordActivity(15, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }
        std::cout << "\n-> Party di The Helens! Melewati 2 tahap waktu.\n";
        ps.vitals.applyActivityDrain(30, 15, 0, true);
        ps.vitals.applyRawDelta(0, 0, 50);
        std::cout << "  [+] Suasana pecah! Mood +50.\n";
        ps.partyCount++;
        advanceTimeWithSideEffects(ps, 2, false);
    }

    void doWorkShopeeFood(PlayerState& ps) {
        if (!ps.hasMotor) {
            std::cout << "  [!] Pekerjaan Driver ShopeeFood memerlukan motor!\n";
            return;
        }
        if (ps.fuel < 0.2) {
            std::cout << "  [!] Bensin motor terlalu sedikit (< 0.2 L) untuk narik ShopeeFood. Isi bensin dulu.\n";
            return;
        }
        std::string reason;
        if (!ps.vitals.canAffordActivity(25, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }

        int extraHealthPenalty = ps.vitals.isLelah() ? 10 : 0;
        ps.vitals.applyActivityDrain(extraHealthPenalty, 25, 10, true);
        if (extraHealthPenalty > 0) {
            std::cout << "  [!] Bekerja dalam keadaan Lelah menyebabkan pengurangan ekstra 10 Health dasar.\n";
        }
        ps.fuel -= 0.2;
        if (ps.fuel < 0.0) ps.fuel = 0.0;

        ps.finance.earn(ps.time.getDay(), ps.time.getStage(), "Gaji Driver ShopeeFood", 175000);
        ps.workCount++;
        std::cout << "  [+] Orderan lancar! Kamu mendapat Rp175.000 (melewati 1 tahap waktu).\n";
        advanceTimeWithSideEffects(ps, 1, false);
    }

    void doWorkEsTeh(PlayerState& ps) {
        if (ps.currentMap != MapId::KOS) {
            std::cout << "  [!] Menjaga Stand Es Teh hanya dapat dilakukan di Map Kos!\n";
            return;
        }
        std::string reason;
        if (!ps.vitals.canAffordActivity(25, reason)) {
            std::cout << "  [!] " << reason << "\n";
            return;
        }

        int extraHealthPenalty = ps.vitals.isLelah() ? 10 : 0;
        ps.vitals.applyActivityDrain(extraHealthPenalty, 25, 10, true);
        if (extraHealthPenalty > 0) {
            std::cout << "  [!] Bekerja dalam keadaan Lelah menyebabkan pengurangan ekstra 10 Health dasar.\n";
        }

        // 2 tahap waktu x Rp100.000/tahap = Rp200.000
        ps.finance.earn(ps.time.getDay(), ps.time.getStage(), "Gaji Jaga Stand Es Teh (2 tahap)", 200000);
        ps.workCount++;
        std::cout << "  [+] Selesai jaga Stand Es Teh! Kamu mendapat Rp200.000 (melewati 2 tahap waktu).\n";
        advanceTimeWithSideEffects(ps, 2, false);
    }

    void doRefuel(PlayerState& ps) {
        if (!ps.hasMotor) return;
        double needed = MAX_FUEL - ps.fuel;
        if (needed < 0.1) {
            std::cout << "  [i] Tangki bensin sudah penuh (5.0 L).\n";
            return;
        }
        int maxLiters = static_cast<int>(std::ceil(needed));
        std::cout << "\nISI BENSIN (Rp10.000/liter | Tangki saat ini: " << FormatHelper::formatFuel(ps.fuel) << "/5.0 L)\n";
        int liters = InputHelper::readIntRange("Mau isi berapa liter? (0 batal, maks " + std::to_string(maxLiters) + "): ", 0, maxLiters);
        if (liters == 0) return;

        int64_t cost = static_cast<int64_t>(liters) * FUEL_PRICE_PER_LITER;
        if (!ps.finance.spend(ps.time.getDay(), ps.time.getStage(), "Isi Bensin " + std::to_string(liters) + "L", BudgetCategory::TRANSPORT, cost)) {
            std::cout << "  [!] Uang tidak cukup (" << FormatHelper::formatRupiah(cost) << ").\n";
            return;
        }
        ps.fuel += static_cast<double>(liters);
        if (ps.fuel > MAX_FUEL) ps.fuel = MAX_FUEL;
        std::cout << "  [+] Bensin terisi! Tangki sekarang: " << FormatHelper::formatFuel(ps.fuel) << ".\n";
    }

    void doMoveLocation(PlayerState& ps) {
        MapId prevMap = ps.currentMap;
        BuildingId prevBld = ps.currentBuilding;
        bool mustOrderKopken = false;

        if (!transportService.moveInsideOrAcrossMap(ps, mustOrderKopken)) {
            return;
        }

        if (mustOrderKopken) {
            std::cout << "\n[ATURAN KOPKEN] Kamu wajib memesan minimal 1 menu sebelum masuk Kopken!\n";
            Item menu[10];
            int n = ShopCatalog::getKopkenItems(menu);
            if (!buyFromMenu(ps, "PESAN WAJIB MASUK KOPKEN", menu, n, BudgetCategory::JAJAN, true)) {
                std::cout << "  [i] Kamu batal masuk Kopken dan kembali ke " << FormatHelper::buildingName(prevBld) << ".\n";
                ps.currentMap = prevMap;
                ps.currentBuilding = prevBld;
            }
        }
    }
};

// ============================================================================
// 17. GAME ENGINE (SRP: Alur Setup New Game, Menu Dinamis 1..N+4, & Main Loop)
// ============================================================================
class GameEngine {
private:
    RandomGenerator rng;
    PlayerState state;
    ActivityController controller;

    void setupNewGame() {
        state.reset();
        UIView::printDivider();
        std::cout << "MULAI PERMAINAN BARU - PILIH MODE KESULITAN\n";
        UIView::printThinDivider();
        std::cout << "1. Hard   -> Uang Kos Rp1.000.000, Uang Bulanan Rp1.000.000, Tanpa Motor\n";
        std::cout << "2. Medium -> Uang Kos Rp1.300.000, Uang Bulanan Rp1.500.000, Dapat Motor\n";
        std::cout << "3. Easy   -> Uang Kos Rp1.500.000, Uang Bulanan Rp2.000.000, Dapat Motor\n";
        int mode = InputHelper::readIntRange("Pilih mode (1-3): ", 1, 3);

        int64_t kosMoney = 1000000;
        int64_t monthlyMoney = 1000000;
        state.difficulty = static_cast<Difficulty>(mode);
        if (mode == 1) {
            kosMoney = 1000000; monthlyMoney = 1000000; state.hasMotor = false; state.fuel = 0.0;
        } else if (mode == 2) {
            kosMoney = 1300000; monthlyMoney = 1500000; state.hasMotor = true; state.fuel = 2.5;
        } else {
            kosMoney = 1500000; monthlyMoney = 2000000; state.hasMotor = true; state.fuel = 2.5;
        }

        // Pilih 1 dari 5 Kos
        UIView::printDivider();
        std::cout << "PILIH KOS DI SEKITAR UNESA KETINTANG\n";
        std::cout << "Uang Kos: " << FormatHelper::formatRupiah(kosMoney)
                  << " | Uang Bulanan: " << FormatHelper::formatRupiah(monthlyMoney) << "\n";
        UIView::printThinDivider();
        for (int i = 1; i <= 5; i++) {
            KosProperty k = KosCatalog::getKos(i);
            std::cout << i << ". " << k.getName() << " - " << FormatHelper::formatRupiah(k.getRentPrice()) << "\n"
                      << "   Jarak: " << FormatHelper::distanceName(k.getDistanceToCampus())
                      << " | Token: " << (k.isElectricityIncluded() ? "Termasuk" : "Bayar sendiri (" + FormatHelper::formatRupiah(k.getElectricityCost()) + ")")
                      << " | AC: " << (k.getHasAC() ? "Ada" : "Tidak") << "\n"
                      << "   KM: " << (k.hasPrivateBathroom() ? "Dalam" : "Luar")
                      << " | Dapur: " << (k.getHasKitchen() ? "Ada" : "Tidak")
                      << " | Wifi: " << (k.hasFastWifi() ? "Gacor" : "Lemot") << "\n";
        }

        int kosChoice = 1;
        while (true) {
            kosChoice = InputHelper::readIntRange("Pilih Kos (1-5): ", 1, 5);
            KosProperty chosen = KosCatalog::getKos(kosChoice);
            int64_t totalAvailable = kosMoney + monthlyMoney;
            int64_t upfrontNeed = chosen.getRentPrice() + chosen.getElectricityCost();
            if (upfrontNeed > totalAvailable) {
                std::cout << "  [!] Total uangmu tidak cukup untuk kos & token ini.\n";
                continue;
            }
            state.kos = chosen;
            break;
        }

        // Hitung sisa/tambahan uang kos ke uang bulanan
        int64_t diffKos = kosMoney - state.kos.getRentPrice();
        int64_t startingMonthly = monthlyMoney + diffKos;
        state.finance.setInitialBalance(startingMonthly + state.kos.getRentPrice());
        state.finance.spend(1, TimeStage::PAGI, "Sewa " + state.kos.getName(), BudgetCategory::LAINNYA, state.kos.getRentPrice());

        if (state.kos.getElectricityCost() > 0) {
            state.finance.spend(1, TimeStage::PAGI, "Token Listrik Kos (1 Bulan)", BudgetCategory::LAINNYA, state.kos.getElectricityCost());
            std::cout << "  -> Token listrik bulanan sebesar "
                      << FormatHelper::formatRupiah(state.kos.getElectricityCost()) << " telah dibayar.\n";
        }
        std::cout << "  -> Sisa uang bulanan siap pakai: " << FormatHelper::formatRupiah(state.finance.getBalance()) << "\n";

        // Rancangan Anggaran Keuangan Awal (5 kategori)
        UIView::printDivider();
        std::cout << "BUAT RANCANGAN ANGGARAN KEUANGAN (30 HARI)\n";
        std::cout << "Dana tersedia: " << FormatHelper::formatRupiah(state.finance.getBalance()) << "\n";
        std::cout << "(Masukkan angka nominal Rupiah tanpa titik, misal 400000)\n";
        UIView::printThinDivider();

        for (int i = 0; i < 5; i++) {
            BudgetCategory cat = static_cast<BudgetCategory>(i);
            int64_t val = InputHelper::readMoney(
                "  Anggaran " + FormatHelper::categoryName(cat, state.hasMotor) + " (Rp): ",
                0, 100000000LL
            );
            state.finance.setBudgetPlan(cat, val);
        }

        SaveManager::saveGame(state);
        std::cout << "\n[+] Permainan dimulai! Selamat menjalani 30 hari sebagai Maba UNESA Ketintang!\n";
        InputHelper::pause();
    }

    int buildLocationActions(ActionCode actions[15], std::string labels[15]) const {
        int n = 0;
        BuildingId b = state.currentBuilding;

        if (b == BuildingId::KAMAR_KOS) {
            actions[n] = ActionCode::MAKAN;  labels[n++] = "Makan";
            actions[n] = ActionCode::NUGAS;  labels[n++] = "Nugas";
            actions[n] = ActionCode::JAJAN;  labels[n++] = "Jajan";
            actions[n] = ActionCode::KULIAH; labels[n++] = "Kuliah";
            actions[n] = ActionCode::TIDUR;  labels[n++] = "Tidur";
            actions[n] = ActionCode::MANDI;  labels[n++] = "Mandi";
        } else if (b == BuildingId::DAPUR_KOS) {
            actions[n] = ActionCode::MASAK;  labels[n++] = "Masak";
        } else if (b == BuildingId::MINIMARKET_KOS || b == BuildingId::MINIMARKET_KAMPUS || b == BuildingId::WARTEG_KOS) {
            actions[n] = ActionCode::BELANJA; labels[n++] = "Belanja";
        } else if (b == BuildingId::KOPKEN || b == BuildingId::KAFE) {
            actions[n] = ActionCode::BELANJA; labels[n++] = "Belanja";
            actions[n] = ActionCode::NUGAS;   labels[n++] = "Nugas";
            actions[n] = ActionCode::KULIAH;  labels[n++] = "Kuliah";
            actions[n] = ActionCode::JAJAN;   labels[n++] = "Jajan";
        } else if (b == BuildingId::FOOD_COURT) {
            actions[n] = ActionCode::BELANJA; labels[n++] = "Belanja (Pilih Warung)";
            actions[n] = ActionCode::MAKAN;   labels[n++] = "Makan";
            actions[n] = ActionCode::JAJAN;   labels[n++] = "Jajan";
        } else if (b == BuildingId::KELAS) {
            actions[n] = ActionCode::KULIAH;  labels[n++] = "Kuliah / Ikuti Event Kampus";
        } else if (b == BuildingId::HELENS) {
            actions[n] = ActionCode::PARTY;   labels[n++] = "Party";
        }

        // Opsi Kerja sesuai aturan lokasi & kepemilikan motor
        if (state.hasMotor) {
            actions[n] = ActionCode::KERJA_SHOPEE; labels[n++] = "Kerja: Driver ShopeeFood (Rp175.000)";
            actions[n] = ActionCode::ISI_BENSIN;   labels[n++] = "Isi Bensin Motor";
        }
        if (state.currentMap == MapId::KOS) {
            actions[n] = ActionCode::KERJA_ESTEH;  labels[n++] = "Kerja: Jaga Stand Es Teh (Rp200.000)";
        }

        // Opsi kesehatan saat Lesu/Sakit
        if (state.vitals.getHealth() <= 50 && state.inventory.countByType(ItemType::OBAT) > 0) {
            actions[n] = ActionCode::MINUM_OBAT; labels[n++] = "Minum Obat";
        }
        if (state.vitals.isSick()) {
            actions[n] = ActionCode::BEROBAT_RS; labels[n++] = "Berobat ke Rumah Sakit";
        }

        // Pindah bangunan atau map
        actions[n] = ActionCode::PINDAH_LOKASI; labels[n++] = "Pindah Bangunan / Map";
        return n;
    }

    void executeAction(ActionCode code) {
        switch (code) {
            case ActionCode::MAKAN:         controller.doEat(state); break;
            case ActionCode::NUGAS:         controller.doAssignment(state); break;
            case ActionCode::JAJAN:         controller.doSnack(state); break;
            case ActionCode::KULIAH:        controller.doAttendClassOrEvent(state); break;
            case ActionCode::TIDUR:         controller.doSleep(state); break;
            case ActionCode::MANDI:         controller.doShower(state); break;
            case ActionCode::MASAK:         controller.doCook(state); break;
            case ActionCode::BELANJA:       controller.doShop(state); break;
            case ActionCode::PARTY:         controller.doParty(state); break;
            case ActionCode::KERJA_SHOPEE:  controller.doWorkShopeeFood(state); break;
            case ActionCode::KERJA_ESTEH:   controller.doWorkEsTeh(state); break;
            case ActionCode::MINUM_OBAT:    controller.doMedicine(state); break;
            case ActionCode::BEROBAT_RS:    controller.doHospitalVisit(state); break;
            case ActionCode::ISI_BENSIN:    controller.doRefuel(state); break;
            case ActionCode::PINDAH_LOKASI: controller.doMoveLocation(state); break;
        }
    }

    void runGameplayLoop() {
        while (!state.time.isFinished() && !state.droppedOut) {
            ActiveEventInfo ev = state.academic.inspectCurrentEvent(state.time.getDay(), state.time.getStage(), rng);
            UIView::showHUD(state, ev);

            ActionCode actions[15];
            std::string labels[15];
            int n = buildLocationActions(actions, labels);

            // 1..N: Aktivitas lokasi
            for (int i = 0; i < n; i++) {
                std::cout << (i + 1) << ". " << labels[i] << "\n";
            }
            // N+1 .. N+4: Menu tetap (Inventaris, Catatan Keuangan, Jadwal Kuliah, Exit)
            std::cout << (n + 1) << ". Inventaris\n";
            std::cout << (n + 2) << ". Catatan Keuangan\n";
            std::cout << (n + 3) << ". Jadwal Kuliah\n";
            std::cout << (n + 4) << ". Exit\n";

            int choice = InputHelper::readIntRange("\nPilih angka (1-" + std::to_string(n + 4) + "): ", 1, n + 4);

            if (choice <= n) {
                executeAction(actions[choice - 1]);
            } else if (choice == n + 1) {
                UIView::showInventory(state);
            } else if (choice == n + 2) {
                UIView::showFinanceReport(state);
            } else if (choice == n + 3) {
                UIView::showSchedule(state);
            } else if (choice == n + 4) {
                if (InputHelper::readYesNo("Simpan progres dan kembali ke Menu Awal? (y/n): ")) {
                    SaveManager::saveGame(state);
                    std::cout << "  [+] Progres tersimpan.\n";
                    return;
                }
            }
        }

        // Permainan selesai (Hari ke-30 tuntas atau Drop Out)
        SaveManager::saveGame(state);
        UIView::showFinalStatistics(state);
    }

public:
    GameEngine() : controller(rng) {}

    void run() {
        while (true) {
            UIView::showMainMenu();
            int menu = InputHelper::readIntRange("Pilih menu (1-4): ", 1, 4);
            if (menu == 1) {
                setupNewGame();
                runGameplayLoop();
            } else if (menu == 2) {
                if (!SaveManager::loadGame(state)) {
                    std::cout << "  [!] Save data tidak ditemukan atau rusak.\n";
                    InputHelper::pause();
                } else {
                    std::cout << "  [+] Save data dimuat! Melanjutkan dari Hari ke-" << state.time.getDay()
                              << " (" << FormatHelper::stageName(state.time.getStage()) << ").\n";
                    InputHelper::pause();
                    runGameplayLoop();
                }
            } else if (menu == 3) {
                UIView::showCredits();
            } else if (menu == 4) {
                if (InputHelper::readYesNo("Apakah kamu yakin ingin keluar dari permainan? (y/n): ")) {
                    std::cout << "Terima kasih telah bermain 30 Days in UK (UNESA Ketintang)!\n";
                    break;
                }
            }
        }
    }
};

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================
int main() {
    GameEngine game;
    game.run();
    return 0;
}