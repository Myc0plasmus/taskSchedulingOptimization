#include <bits/stdc++.h>
using namespace std;

/* =========================================================
   SAME SOLUTION STRUCTURE (UNCHANGED)
   ========================================================= */

struct Solution {
    int lmax;
    vector<int> sequence;
    vector<string> schedule;
};

/* =========================================================
   INSTANCE LOADER (UNCHANGED)
   ========================================================= */

bool readInstance(
    const string& filename,
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    int& tau,
    int& break_len)
{
    ifstream fin(filename);

    if (!fin) {
        cerr << "Cannot open file: " << filename << endl;
        return false;
    }

    string tag;
    int n;

    fin >> tag >> n;
    if (tag != "JOBS") return false;

    fin >> tag;
    if (tag != "P1") return false;
    p1.resize(n);
    for (int i = 0; i < n; i++) fin >> p1[i];

    fin >> tag;
    if (tag != "P2") return false;
    p2.resize(n);
    for (int i = 0; i < n; i++) fin >> p2[i];

    fin >> tag;
    if (tag != "D") return false;
    d.resize(n);
    for (int i = 0; i < n; i++) fin >> d[i];

    fin >> tag;
    if (tag != "Tau") return false;
    fin >> tau;

    fin >> tag;
    if (tag != "Break_len") return false;
    fin >> break_len;

    return true;
}

/* =========================================================
   GA CORE STRUCTURES
   ========================================================= */

struct Individual {
    vector<int> perm;
    int fitness;
};

int n_global;
vector<int> p1_g, p2_g, d_g;
int tau_g, break_g;

/* =========================================================
   DECODER (your scheduling logic preserved!)
   ========================================================= */

Solution decode(const vector<int>& perm) {
    int n = perm.size();

    int C1 = 0;
    int C2 = 0;
    int lastBreakEnd2 = 0;
    int Lmax = INT_MIN;

    vector<string> log;

    for (int idx = 0; idx < n; idx++) {
        int j = perm[idx];

        // MACHINE 1
        int startM1 = C1;
        int endM1 = startM1 + p1_g[j];
        C1 = endM1;

        log.push_back("Maszyna 1 - Zadanie " + to_string(j + 1) +
                      ": [" + to_string(startM1) + " -> " + to_string(endM1) + "]");

        // MACHINE 2
        int startM2 = max(C2, endM1);
        int current_lastBreakEnd = lastBreakEnd2;

        if (startM2 + p2_g[j] - current_lastBreakEnd > tau_g) {

            int breakStart = current_lastBreakEnd + tau_g - break_g;
            breakStart = max(breakStart, C2);

            int breakEnd = breakStart + break_g;

            log.push_back("Przerwa (niedostepnosc): [" +
                          to_string(breakStart) + " -> " +
                          to_string(breakEnd) + "]");

            C2 = breakEnd;
            lastBreakEnd2 = breakEnd;

            startM2 = max(C2, endM1);
        }

        int endM2 = startM2 + p2_g[j];

        log.push_back("Maszyna 2 - Zadanie " + to_string(j + 1) +
                      ": [" + to_string(startM2) + " -> " +
                      to_string(endM2) + "]");

        int L = endM2 - d_g[j];
        Lmax = max(Lmax, L);

        C2 = endM2;
    }

    return {Lmax, perm, log};
}

/* =========================================================
   FITNESS
   ========================================================= */

int fitness(const vector<int>& perm) {
    return decode(perm).lmax;
}

/* =========================================================
   GA OPERATORS
   ========================================================= */

vector<int> tournament(const vector<Individual>& pop) {
    int a = rand() % pop.size();
    int b = rand() % pop.size();
    return (pop[a].fitness < pop[b].fitness) ? pop[a].perm : pop[b].perm;
}

vector<int> crossoverOX(const vector<int>& p1, const vector<int>& p2) {
    int n = p1.size();
    vector<int> child(n, -1);

    int l = rand() % n;
    int r = rand() % n;
    if (l > r) swap(l, r);

    unordered_set<int> used;

    for (int i = l; i <= r; i++) {
        child[i] = p1[i];
        used.insert(p1[i]);
    }

    int idx = (r + 1) % n;
    for (int i = 0; i < n; i++) {
        int val = p2[(r + 1 + i) % n];
        if (!used.count(val)) {
            child[idx] = val;
            idx = (idx + 1) % n;
        }
    }

    return child;
}

void mutate(vector<int>& perm) {
    int n = perm.size();
    int i = rand() % n;
    int j = rand() % n;
    swap(perm[i], perm[j]);
}

/* =========================================================
   GA SOLVER (replaces branch and bound)
   ========================================================= */

Solution geneticAlgorithm(int popSize = 100,
                         int generations = 500,
                         double mutRate = 0.2, bool long_output=false)
{
    // Seed random properly if not done elsewhere
    static bool seeded = false;
    if (!seeded) { srand(time(NULL)); seeded = true; }

    vector<Individual> pop;
    vector<int> base(n_global);
    iota(base.begin(), base.end(), 0);

    // Initial population
    for (int i = 0; i < popSize; i++) {
        vector<int> p = base;

        if (i == 0) {
            // EDD rule (Earliest Due Date) champion
            sort(p.begin(), p.end(), [](int a, int b) {
                return d_g[a] < d_g[b];
            });
        } else {
            random_shuffle(p.begin(), p.end());
        }

        pop.push_back({p, fitness(p)});
    }

    Individual best = pop[0];

    for (int g = 0; g < generations; g++) {
        vector<Individual> newPop;
        
        int current_gen_best = INT_MAX;
        long long current_gen_sum = 0;

        for (int i = 0; i < popSize; i++) {
            vector<int> p1 = tournament(pop);
            vector<int> p2 = tournament(pop);

            vector<int> child = crossoverOX(p1, p2);

            if ((double)rand() / RAND_MAX < mutRate)
                mutate(child);

            Individual ind;
            ind.perm = child;
            ind.fitness = fitness(child);

            if (ind.fitness < best.fitness)
                best = ind;

            if (ind.fitness < current_gen_best)
                current_gen_best = ind.fitness;

            current_gen_sum += ind.fitness;
            newPop.push_back(ind);
        }

        pop = newPop;

        // MODIFIED LOGGING SECTION
        if ((g % 50 == 0 || g == generations - 1) && long_output) {
            double avg = (double)current_gen_sum / popSize;
            cerr << "Gen " << g 
                 << " | All-Time Best Lmax: " << best.fitness 
                 << " | Gen Best: " << current_gen_best 
                 << " | Gen Avg: " << fixed << setprecision(1) << avg << "\n";
        }
    }

    return decode(best.perm);
}

/* =========================================================
   MAIN (UNCHANGED INTERFACE)
   ========================================================= */

int main(int argc, char* argv[]) {

    bool long_output = false;

    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " instance.txt [--long]\n";
        return 1;
    }

    if (argc == 3 && string(argv[2]) == "--long")
        long_output = true;

    vector<int> p1, p2, d;
    int tau, break_duration;

    if (!readInstance(argv[1], p1, p2, d, tau, break_duration))
        return 1;

    p1_g = p1;
    p2_g = p2;
    d_g = d;
    tau_g = tau;
    break_g = break_duration;
    n_global = p1.size();

	int popSize = 100;
	int generations = 500;
	double mutRate = 0.2;


    auto start = chrono::high_resolution_clock::now();

    Solution sol = geneticAlgorithm(popSize, generations, mutRate, long_output);

    auto stop = chrono::high_resolution_clock::now();

    auto duration =
        chrono::duration_cast<chrono::microseconds>(stop - start);

    if (!long_output) {
        cout << "Lmax: " << sol.lmax << "\n";
        cout << "Czas: " << duration.count() << " us\n";
        return 0;
    }

    cout << "================= INSTANCJA =================\n";

    cout << "p1: ";
    for (int i = 0; i < p1.size(); i++)
        cout << p1[i] << (i + 1 == p1.size() ? "" : " ");
    cout << "\n";

    cout << "p2: ";
    for (int i = 0; i < p2.size(); i++)
        cout << p2[i] << (i + 1 == p2.size() ? "" : " ");
    cout << "\n";

    cout << "d : ";
    for (int i = 0; i < d.size(); i++)
        cout << d[i] << (i + 1 == d.size() ? "" : " ");
    cout << "\n";
    cout << "tau: " << tau
         << ", przerwa: " << break_duration << "\n";
    cout << "\n";
    cout << "Lmax: " << sol.lmax << "\n";
    cout << "Czas: " << duration.count() << " us\n";
    cout << "\n";

    cout << "================= WYNIKI =================\n";
    cout << "Lmax = " << sol.lmax << "\n";
    cout << "Czas: " << duration.count() << " us\n";

    cout << "Kolejnosc zadan: ";
    for (int i = 0; i < sol.sequence.size(); i++)
        cout << sol.sequence[i] + 1
             << (i + 1 == sol.sequence.size() ? "" : " -> ");


	cout << "\n------------------------------------------\n";

	cout << "Harmonogram pracy na Maszynie 1:\n";
	for (const string& s : sol.schedule)
		if (s.find("Maszyna 1") != string::npos)
			cout << "  " << s << "\n";

	cout << "------------------------------------------\n";

	cout << "Harmonogram pracy na Maszynie 2:\n";
	for (const string& s : sol.schedule)
		if (s.find("Maszyna 2") != string::npos ||
			s.find("Przerwa") != string::npos)
			cout << "  " << s << "\n";

	cout << "==========================================\n";

    return 0;
}
