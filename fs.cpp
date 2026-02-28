#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <Windows.h>
#include <random>
#include <cmath>
#include <algorithm>
#include <ctime>

// --- STRUKTUREN ---
struct Spieler {
    std::string vorname;
    std::string nachname;
    std::string position;
    double staerke;
    int tore = 0;
    double talentFaktor = 1.0;
    double frische = 100.0;
    double monatsGehalt = 0.0;

    int geburtsTag;
    int geburtsMonat;
    int geburtsJahr;

    // Hilfsfunktion: Berechnet das Alter basierend auf dem aktuellen Spieldatum
    int getAlter(int aktuellesJahr, int aktuellerMonat = 8) const {
        int alter = aktuellesJahr - geburtsJahr;
        if (geburtsMonat > aktuellerMonat) alter--;
        return alter;
    }
};

struct VereinStatistik {
    std::string name;
    int spiele = 0, siege = 0, unentschieden = 0, niederlagen = 0;
    int toreErzielt = 0, toreKassiert = 0, punkte = 0;
};

struct Begegnung {
    int heimIndex;
    int gastIndex;
};

struct Verein {
    std::string name;
    std::vector<Spieler> kader;
    VereinStatistik statistik;
    double budget; // In Millionen EUR

    double getTeamSchnitt() const {
        double summe = 0;
        for (const auto& s : kader) summe += s.staerke;
        return (kader.empty()) ? 0 : (summe / (double)kader.size());
    }
};

// --- HILFSFUNKTIONEN ---
int sichtbareLaenge(const std::string& s) {
    int len = 0;
    for (unsigned int i = 0; i < s.length(); i++) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) len++;
    }
    return len;
}

std::string formatName(std::string name, int width) {
    int extra = width - sichtbareLaenge(name);
    return (extra > 0) ? name + std::string(extra, ' ') : name.substr(0, width);
}

double berechneMarktwert(const Spieler& s, int aktuellesJahr) {
    int alter = s.getAlter(aktuellesJahr);
    double basis = 0.15 * std::exp(0.70 * s.staerke);
    double alterDiff = alter - 24;
    double altersAbzug = std::pow(alterDiff, 2) * 0.04;
    double altersFaktor = (std::max)(0.1, 1.0 - altersAbzug);
    double wert = basis * altersFaktor * s.talentFaktor;
    wert += (s.tore * 0.25);
    return std::round(wert * 10) / 10.0;
}

double berechneMonatlicheGehaelter(const Verein& v) {
    double summe = 0;
    for (const auto& s : v.kader) summe += s.monatsGehalt;
    return summe;
}

void sortiereTabelle(std::vector<VereinStatistik>& tabelle) {
    std::sort(tabelle.begin(), tabelle.end(), [](const VereinStatistik& a, const VereinStatistik& b) {
        if (a.punkte != b.punkte) return a.punkte > b.punkte;
        int diffA = a.toreErzielt - a.toreKassiert;
        int diffB = b.toreErzielt - b.toreKassiert;
        if (diffA != diffB) return diffA > diffB;
        return a.toreErzielt > b.toreErzielt;
        });
}

void verbraucheFrische(Verein& v) {
    for (auto& s : v.kader) {
        double verlust = 8.0 + (rand() % 7);
        s.frische = (std::max)(0.0, s.frische - verlust);
    }
}

void regeneriereFrische(std::vector<Verein>& liga) {
    for (auto& v : liga) {
        for (auto& s : v.kader) {
            s.frische = (std::min)(100.0, s.frische + 12.0);
        }
    }
}

// --- LOGIK ---
void weiseToreZu(Verein& v, int tore) {
    if (tore <= 0) return;
    static std::mt19937 gen(std::random_device{}());
    for (int t = 0; t < tore; ++t) {
        std::vector<double> gewichte;
        for (const auto& s : v.kader) {
            double gewicht = s.staerke;
            if (s.position == "ST") gewicht *= 5.0;
            else if (s.position == "MF") gewicht *= 2.5;
            else if (s.position == "ABW") gewicht *= 0.4;
            else gewicht *= 0.01;
            gewichte.push_back(gewicht);
        }
        std::discrete_distribution<int> d(gewichte.begin(), gewichte.end());
        v.kader[d(gen)].tore++;
    }
}

void simuliereSpiel(Verein& heim, Verein& gast, bool silent = false) {
    static std::mt19937 gen(std::random_device{}());
    double diff = heim.getTeamSchnitt() - gast.getTeamSchnitt();
    double lambdaH = (std::max)(0.1, 1.3 + (diff * 0.4));
    double lambdaG = (std::max)(0.1, 1.3 - (diff * 0.4));

    std::poisson_distribution<int> distH(lambdaH), distG(lambdaG);
    int tH = distH(gen), tG = distG(gen);

    heim.statistik.spiele++; gast.statistik.spiele++;
    heim.statistik.toreErzielt += tH; heim.statistik.toreKassiert += tG;
    gast.statistik.toreErzielt += tG; gast.statistik.toreKassiert += tH;

    weiseToreZu(heim, tH); weiseToreZu(gast, tG);
    verbraucheFrische(heim); verbraucheFrische(gast);

    if (tH > tG) { heim.statistik.siege++; heim.statistik.punkte += 3; gast.statistik.niederlagen++; }
    else if (tH < tG) { gast.statistik.siege++; gast.statistik.punkte += 3; heim.statistik.niederlagen++; }
    else { heim.statistik.unentschieden++; heim.statistik.punkte += 1; gast.statistik.unentschieden++; gast.statistik.punkte += 1; }

    if (!silent) std::cout << "  " << formatName(heim.name, 18) << " vs. " << formatName(gast.name, 18) << "  " << tH << ":" << tG << std::endl;
}

void resetFuerNeueSaison(std::vector<Verein>& liga) {
    for (auto& v : liga) {
        v.statistik.spiele = 0; v.statistik.siege = 0; v.statistik.unentschieden = 0;
        v.statistik.niederlagen = 0; v.statistik.toreErzielt = 0; v.statistik.toreKassiert = 0;
        v.statistik.punkte = 0;
        for (auto& s : v.kader) s.tore = 0;
    }
}

// --- VIEWS ---
void zeigeTorschuetzen(const std::vector<Verein>& liga) {
    struct Torschuetze { std::string name; std::string team; int tore; };
    std::vector<Torschuetze> liste;
    for (const auto& v : liga) {
        for (const auto& s : v.kader) if (s.tore > 0) liste.push_back({ s.vorname + " " + s.nachname, v.name, s.tore });
    }
    std::sort(liste.begin(), liste.end(), [](const Torschuetze& a, const Torschuetze& b) {
        return (a.tore != b.tore) ? a.tore > b.tore : a.name < b.name;
        });

    system("cls");
    std::cout << "=== TOP-TORSCHÜTZEN ===\n\n";
    std::cout << " # | " << formatName("Spieler", 22) << " | " << formatName("Verein", 18) << " | Tore\n";
    std::cout << std::string(60, '-') << std::endl;
    int limit = (int)(std::min)((size_t)15, liste.size());
    for (int i = 0; i < limit; ++i) {
        std::cout << std::right << std::setw(2) << (i + 1) << ". | " << formatName(liste[i].name, 22) << " | " << formatName(liste[i].team, 18) << " | " << liste[i].tore << std::endl;
    }
}

void zeigeKader(const Verein& v, int aktuellesJahr) {
    system("cls");
    std::cout << "=== KADER: " << v.name << " ===\n";

    double gesamtWert = 0;
    for (const auto& s : v.kader) gesamtWert += berechneMarktwert(s, aktuellesJahr);

    std::cout << "Kontostand: " << std::fixed << std::setprecision(1) << v.budget << " Mio. EUR | ";
    std::cout << "Kaderwert: " << gesamtWert << " Mio. EUR\n";
    std::cout << "Team-Schnitt: " << std::setprecision(1) << v.getTeamSchnitt() << "\n\n";

    // Header - Exakt abgestimmt auf die Datenzeile
    // Nr(4) Pos(5) Name(22) Alt(5) STR(6) GEH(7) FRI(6) Tore(6) Wert(10)
    std::cout << std::left << std::setw(4) << "Nr." << " | "
        << std::left << std::setw(4) << "Pos" << " | "
        << std::left << std::setw(20) << "Name" << " | "
        << std::right << std::setw(3) << "Alt" << " | "
        << std::right << std::setw(4) << "STR" << " | "
        << std::right << std::setw(5) << "GEH" << " | "
        << std::right << std::setw(4) << "FRI" << " | "
        << std::right << std::setw(4) << "Tore" << " | "
        << std::right << std::setw(8) << "Wert" << "\n";

    std::cout << std::string(82, '-') << std::endl;

    for (int i = 0; i < (int)v.kader.size(); ++i) {
        const auto& s = v.kader[i];
        std::cout << std::left << std::setw(4) << (i + 1)
            << " | " << std::left << std::setw(4) << s.position
            << " | " << std::left << std::setw(20) << formatName(s.vorname + " " + s.nachname, 20)
            << " | " << std::right << std::setw(3) << s.getAlter(aktuellesJahr)
            << " | " << std::fixed << std::setprecision(1) << std::right << std::setw(4) << s.staerke
            << " | " << std::right << std::setw(5) << s.monatsGehalt
            << " | " << std::right << std::setw(3) << (int)s.frische << "%"
            << " | " << std::right << std::setw(4) << s.tore
            << " | " << std::fixed << std::setprecision(1) << std::right << std::setw(5) << berechneMarktwert(s, aktuellesJahr) << " Mio.\n";
    }
}

void zeigeFinanzen(const Verein& v) {
    system("cls");
    double ausgaben = 0;
    for (const auto& s : v.kader) ausgaben += s.monatsGehalt;

    std::cout << "=== FINANZÜBERSICHT: " << v.name << " ===\n\n";
    std::cout << std::left << std::setw(25) << "Posten" << " | " << "Betrag (Mio. EUR)\n";
    std::cout << std::string(45, '-') << "\n";

    // Ausgaben
    std::cout << std::left << std::setw(25) << "Spielergehälter (mtl.)" << " | -" << std::fixed << std::setprecision(2) << ausgaben << "\n";
    std::cout << std::left << std::setw(25) << "Stadionunterhalt (mtl.)" << " | -0.15\n";

    std::cout << std::string(45, '-') << "\n";

    // Einnahmen
    std::cout << std::left << std::setw(25) << "Sponsoring (mtl.)" << " | +0.80\n";
    std::cout << std::left << std::setw(25) << "Ticketverkauf (Schnitt)" << " | +1.20\n";

    std::cout << std::string(45, '-') << "\n";
    double bilanz = 0.80 + 1.20 - ausgaben - 0.15;
    std::cout << std::left << std::setw(25) << "MONATLICHE BILANZ" << " | " << (bilanz >= 0 ? "+" : "") << bilanz << " Mio. EUR\n";
    std::cout << "\nAktueller Kontostand: " << std::fixed << std::setprecision(1) << v.budget << " Mio. EUR\n";
    // Kein cin hier, das machen wir in der Hauptschleife
}

void zeigeTabelle(std::vector<VereinStatistik> tabelle, const std::string& meinTeamName) {
    sortiereTabelle(tabelle);
    system("cls");
    std::cout << "--- AKTUELLER TABELLENSTAND ---\n";
    std::cout << " # | " << formatName("Team", 20) << "| Sp |  S |  U |  N |  Tore  | Diff | Pkt\n";
    std::cout << std::string(75, '-') << std::endl;
    for (int i = 0; i < (int)tabelle.size(); ++i) {
        const auto& v = tabelle[i];
        int diff = v.toreErzielt - v.toreKassiert;
        std::cout << (v.name == meinTeamName ? ">" : " ") << std::right << std::setw(2) << (i + 1) << ".| " << formatName(v.name, 20) << "| " << std::setw(2) << v.spiele << " | " << std::setw(2) << v.siege << " | " << std::setw(2) << v.unentschieden << " | " << std::setw(2) << v.niederlagen << " | " << std::setw(2) << v.toreErzielt << ":" << std::left << std::setw(3) << v.toreKassiert << "| " << std::right << std::setw(4) << diff << " | " << std::setw(3) << v.punkte << std::endl;
    }
}

int getLigaIndexVonPlatz(int platz, const std::vector<Verein>& liga) {
    std::vector<VereinStatistik> s;
    for (const auto& v : liga) s.push_back(v.statistik);
    sortiereTabelle(s);
    if (platz < 1 || platz >(int)s.size()) return 0;
    for (int i = 0; i < (int)liga.size(); ++i) if (liga[i].name == s[platz - 1].name) return i;
    return 0;
}

void schuetteTVGelderAus(std::vector<Verein>& liga) {
    // Wir brauchen die aktuelle Abschlusstabelle
    std::vector<VereinStatistik> tabelle;
    for (auto& v : liga) tabelle.push_back(v.statistik);
    sortiereTabelle(tabelle);

    for (int i = 0; i < (int)tabelle.size(); ++i) {
        // Platz 1 (i=0) bekommt 50 Mio, Platz 18 (i=17) bekommt ca. 10 Mio.
        double geld = 50.0 - (i * 2.35);

        // Den richtigen Verein in der Originalliste finden und Geld addieren
        for (auto& v : liga) {
            if (v.name == tabelle[i].name) {
                v.budget += geld;
                break;
            }
        }
    }
}

std::vector<std::vector<Begegnung>> erstelleSpielplan(int n) {
    std::vector<int> teams(n);
    for (int i = 0; i < n; ++i) teams[i] = i;
    std::vector<std::vector<Begegnung>> saison;
    for (int tag = 0; tag < n - 1; ++tag) {
        std::vector<Begegnung> spiele;
        for (int i = 0; i < n / 2; ++i) spiele.push_back({ teams[i], teams[n - 1 - i] });
        saison.push_back(spiele);
        std::rotate(teams.begin() + 1, teams.end() - 1, teams.end());
    }
    auto rueck = saison;
    for (auto& tag : rueck) for (auto& b : tag) std::swap(b.heimIndex, b.gastIndex);
    saison.insert(saison.end(), rueck.begin(), rueck.end());
    return saison;
}

// --- MAIN ---
int main() {
    SetConsoleOutputCP(65001);
    std::mt19937 gen(std::random_device{}());

    std::vector<std::string> namen = { "Bavaria München", "Westfalen 09", "Borussia München", "Hafenstadt SV", "VfB Schwaben", "Werkself 04", "Eintracht Adler", "RB Sachsen", "Fohlenelf", "SC Breisgau", "Werder Küste", "Augsburg SV", "Mainzer Karneval", "Union Hauptstadt", "Hoffen Dorf", "Bochum Blau", "Heiden Heim", "Darmstadt 98" };
    std::vector<double> basis = { 8.9, 8.4, 8.8, 6.5, 7.5, 8.5, 7.2, 8.1, 6.8, 7.0, 5.5, 5.2, 5.4, 6.2, 6.0, 4.8, 4.5, 3.8 };
    std::vector<std::string> vornamen = { "Max", "Lukas", "Leon", "Finn", "Julian", "Thomas", "Kai", "Mario", "Sandro", "Jonas" };
    std::vector<std::string> nachnamen = { "Müller", "Schmidt", "Weber", "Fischer", "Meyer", "Schulz", "Wagner", "Becker", "Hoffmann" };
    std::vector<std::string> posListe = { "TW", "ABW", "ABW", "ABW", "ABW", "MF", "MF", "MF", "MF", "ST", "ST" };

    int aktuellesJahr = 2026;

    std::cout << "=== BUNDESLIGA SIMULATOR " << aktuellesJahr << " ===\n\n";
    for (int i = 0; i < (int)namen.size(); ++i) std::cout << std::setw(2) << (i + 1) << ". " << formatName(namen[i], 20) << " (STR: " << basis[i] << ")\n";

    int wahl;
    std::cout << "\nWähle dein Team (1-18): ";
    std::cin >> wahl;
    int meinTeamIndex = wahl - 1;
    std::string meinTeamName = namen[meinTeamIndex];

    std::vector<Verein> liga;
    std::uniform_real_distribution<double> tDist(0.8, 1.2);

    for (int i = 0; i < 18; ++i) {
        Verein v; 
        v.name = namen[i]; 
        v.statistik.name = namen[i];

        // Startbudget: Stärke * 10 + Zufall (5-20 Mio)
        std::uniform_real_distribution<double> budgetDist(5.0, 20.0);
        v.budget = (basis[i] * 10.0) + budgetDist(gen);
        for (int j = 0; j < 11; ++j) {
            int zufAlter = 18 + (gen() % 15);
            int gJahr = aktuellesJahr - zufAlter;
            int gMonat = 1 + (gen() % 12);
            int gTag = 1 + (gen() % 28);
            std::uniform_real_distribution<double> sDist((std::max)(0.1, basis[i] - 1.0), (std::min)(9.9, basis[i] + 1.0));

            // Gehaltsformel: Ein Mix aus Stärke und Zufall
            // Beispiel: Stärke 5 -> ca. 0.05 Mio | Stärke 9 -> ca. 0.7 Mio
            double s_wert = sDist(gen);
            double gehalt = std::pow(s_wert / 10.0, 4) * 1.2;
            gehalt = std::round(gehalt * 100.0) / 100.0;

            v.kader.push_back({
                vornamen[gen() % vornamen.size()],
                nachnamen[gen() % nachnamen.size()],
                posListe[j],
                s_wert,          // Nutze den bereits berechneten Wert!
                0,
                tDist(gen),
                100.0,
                gehalt,          // Hier fehlte in deinem push_back auch das Gehalt-Feld!
                gTag,
                gMonat,
                gJahr
                });
        }
        liga.push_back(v);
    }

    auto spielplan = erstelleSpielplan(18);
    int tag = 0;
    char c = ' ';

    while (c != 'q') {
        if (tag < (int)spielplan.size()) {
            system("cls");

            // Wir greifen auf das Budget des gewählten Teams zu:
            double meinBudget = liga[meinTeamIndex].budget;

            std::cout << "=== HAUPTMENU (" << aktuellesJahr << ") ===\n";
            std::cout << "Team: " << formatName(meinTeamName, 18)
                << " | Budget: " << std::fixed << std::setprecision(1) << meinBudget << " Mio. EUR\n";
            std::cout << "Spieltag: " << (tag + 1) << "/34\n";
            std::cout << std::string(50, '-') << "\n\n";

            std::cout << "NAECHSTES SPIEL:\n";
            for (auto& b : spielplan[tag]) if (liga[b.heimIndex].name == meinTeamName || liga[b.gastIndex].name == meinTeamName)
                std::cout << ">> " << formatName(liga[b.heimIndex].name, 18) << " vs. " << liga[b.gastIndex].name << " <<\n";

            std::cout << "\n[s] Simulieren | [a] Alle simulieren | [t] Tabelle | [j] Torjäger | [k] Kader | [f] Finanzen | [q] Beenden\nAuswahl: ";
            std::cin >> c;

            if (c == 'a') {
                while (tag < (int)spielplan.size()) {
                    for (auto& b : spielplan[tag]) simuliereSpiel(liga[b.heimIndex], liga[b.gastIndex], true);
                    tag++;
                    regeneriereFrische(liga);
                }
                std::cout << "\nSaison beendet! Enter drücken..."; std::cin.ignore(1000, '\n'); std::cin.get();
            }
            else if (c == 's') {
                system("cls");
                std::cout << "=== ERGEBNISSE SPIELTAG " << (tag + 1) << " ===\n\n";
                for (auto& b : spielplan[tag]) simuliereSpiel(liga[b.heimIndex], liga[b.gastIndex]);
                tag++;
                regeneriereFrische(liga);
                std::cout << "\nWeiter mit Enter..."; std::cin.ignore(1000, '\n'); std::cin.get();
            }
            // Geänderte Bedingung: Jetzt auch mit 'f' für Finanzen
            else if (c == 't' || c == 'j' || c == 'k' || c == 'f') {
                bool back = false;
                char view = c; // 'view' übernimmt das 'f', 't', 'k' oder 'j' von der ersten Auswahl
                int kIdx = meinTeamIndex;

                while (!back) {
                    if (view == 't') {
                        std::vector<VereinStatistik> tab;
                        for (auto& v : liga) tab.push_back(v.statistik);
                        zeigeTabelle(tab, meinTeamName);
                    }
                    else if (view == 'j') zeigeTorschuetzen(liga);
                    else if (view == 'k') zeigeKader(liga[kIdx], aktuellesJahr);
                    else if (view == 'f') zeigeFinanzen(liga[meinTeamIndex]);

                    // Das Navigations-Menü, das in JEDER dieser Ansichten unten erscheint
                    std::cout << "\n[m] Menü | [t] Tabelle | [j] Torjäger | [k] Kader | [f] Finanzen | [1-18] Team wählen: ";
                    std::string w;
                    std::cin >> w;

                    if (w == "m") back = true;
                    else if (w == "t") view = 't';
                    else if (w == "j") view = 'j';
                    else if (w == "f") view = 'f';
                    else if (w == "k") { view = 'k'; kIdx = meinTeamIndex; }
                    else {
                        try {
                            int p = std::stoi(w);
                            if (p >= 1 && p <= 18) { kIdx = getLigaIndexVonPlatz(p, liga); view = 'k'; }
                        }
                        catch (...) {}
                    }
                }
            }
        }
        else {
            // --- FINALE NAVIGATION (NACH SPIELTAG 34) ---
            bool amEnde = true;
            char view = 'm';
            int kIdx = meinTeamIndex;

            while (amEnde) {
                std::vector<VereinStatistik> endTab;
                for (auto& v : liga) endTab.push_back(v.statistik);
                sortiereTabelle(endTab);

                if (view == 'm') {
                    system("cls");
                    std::cout << "===========================================================\n";
                    std::cout << "                SAISON " << aktuellesJahr << " BEENDET\n";
                    std::cout << "===========================================================\n\n";

                    // Die Meisterschale (ASCII Art)
                    std::cout << "                .-------.                  \n";
                    std::cout << "              o/   V     \\o                \n";
                    std::cout << "              /           \\                \n";
                    std::cout << "              |  MEISTER  |    DEUTSCHER MEISTER " << aktuellesJahr << "\n";
                    std::cout << "              \\           /    " << endTab[0].name << "\n";
                    std::cout << "              o\\         /o                 \n";
                    std::cout << "                '-------'                   \n\n";

                    std::cout << "--- EUROPAPOKAL ---\n";
                    std::cout << "Champions League:  " << endTab[0].name << ", " << endTab[1].name << ", " << endTab[2].name << ", " << endTab[3].name << "\n";
                    std::cout << "Europa League:     " << endTab[4].name << ", " << endTab[5].name << "\n";
                    std::cout << "Conf. League:      " << endTab[6].name << "\n\n";

                    std::cout << "--- ABSTIEGSKAMPF ---\n";
                    std::cout << "Relegation:        " << endTab[15].name << "\n";
                    std::cout << "Absteiger:         " << endTab[16].name << ", " << endTab[17].name << "\n";

                    std::cout << "\n-----------------------------------------------------------\n";

                    // Neu: Finanzielle Vorschau
                    int meinPlatz = 0;
                    for (int i = 0; i < 18; ++i) if (endTab[i].name == meinTeamName) meinPlatz = i + 1;
                    double voraussichtlich = 50.0 - (meinPlatz - 1) * 2.35;

                    std::cout << "--- FINANZEN ---\n";
                    std::cout << "Dein Platz: " << meinPlatz << "\n";
                    std::cout << "Erwartete TV-Gelder: " << std::fixed << std::setprecision(1) << voraussichtlich << " Mio. EUR\n";

                    std::cout << "\n-----------------------------------------------------------\n";

                    std::cout << "[n] NEUE SAISON STARTEN | [t] Tabelle | [j] Torjaeger\n";
                    std::cout << "[k] Mein Kader          | [q] Beenden\n\nAuswahl: ";
                }
                else if (view == 't') {
                    zeigeTabelle(endTab, meinTeamName);
                    std::cout << "\n[m] Finale | [n] Neue Saison: ";
                }
                else if (view == 'j') {
                    zeigeTorschuetzen(liga);
                    std::cout << "\n[m] Finale | [n] Neue Saison: ";
                }
                else if (view == 'k') {
                    zeigeKader(liga[kIdx], aktuellesJahr);
                    std::cout << "\n[m] Finale | [n] Neue Saison: ";
                }

                std::string input;
                std::cin >> input;
                char c_wahl = std::tolower(input[0]);

                if (c_wahl == 'n') {
                    // 1. Erst Gelder auszahlen (bevor die Statistik resettet wird!)
                    schuetteTVGelderAus(liga);

                    // 2. Dann Statistiken für das neue Jahr auf Null setzen
                    resetFuerNeueSaison(liga);

                    aktuellesJahr++;
                    tag = 0;
                    amEnde = false;
                    c = ' ';
                    std::cout << "\nTV-Gelder wurden ausgezahlt!";
                    std::cout << "\nBereite Saison " << aktuellesJahr << " vor...";
                    Sleep(1500);
                }
                else if (c_wahl == 'q') return 0;
                else if (c_wahl == 'm') view = 'm';
                else if (c_wahl == 't') view = 't';
                else if (c_wahl == 'j') view = 'j';
                else if (c_wahl == 'k') { view = 'k'; kIdx = meinTeamIndex; }
                else {
                    try {
                        int p = std::stoi(input);
                        if (p >= 1 && p <= 18) { kIdx = getLigaIndexVonPlatz(p, liga); view = 'k'; }
                    }
                    catch (...) {}
                }
            }
        }
    }
    return 0;
}