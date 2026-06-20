#include <bits/stdc++.h>
using namespace std;

/* =========================================================
   INPUT LAYER (UNCHANGED)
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
    int max_p2 = 0;
    p2.resize(n);
    for (int i = 0; i < n; i++) {
        fin >> p2[i];
        max_p2 = max(max_p2, p2[i]);
    }

    fin >> tag;
    if (tag != "D") return false;
    d.resize(n);
    for (int i = 0; i < n; i++) fin >> d[i];

    fin >> tag;
    if (tag != "Tau") return false;
    fin >> tau;

    if (tau < max_p2) {
        cerr << "Tau lower than highest task\n";
        return false;
    }

    fin >> tag;
    if (tag != "Break_len") return false;
    fin >> break_len;

    return true;
}

/* =========================================================
   BOUNDING & HEURISTIC FUNCTIONS
   ========================================================= */

int calculateBound(unsigned int mask, int n, int current_C2, int current_Lmax, const vector<int>& p2, const vector<int>& d) {
    int lb = current_Lmax;
    for (int i = 0; i < n; i++) {
        if (!(mask & (1U << i))) {
            int completion = current_C2 + p2[i];
            lb = max(lb, completion - d[i]);
        }
    }
    return lb;
}

int getHeuristicUpperBound(int n, const vector<int>& p1, const vector<int>& p2, const vector<int>& d, int tau, int break_duration, vector<int>& out_seq) {
    iota(out_seq.begin(), out_seq.end(), 0);
    sort(out_seq.begin(), out_seq.end(), [&](int a, int b) { return d[a] < d[b]; });
    
    int C1 = 0, C2 = 0, lastBreakEnd2 = 0, Lmax = INT_MIN;
    for (int j : out_seq) {
        C1 += p1[j];
        int startM2 = max(C1, C2);
        if (startM2 + p2[j] - lastBreakEnd2 > tau) {
            int breakStart = max(C2, startM2 - break_duration);
            if (breakStart - lastBreakEnd2 > tau) breakStart = lastBreakEnd2 + tau;
            C2 = breakStart + break_duration;
            lastBreakEnd2 = C2;
            startM2 = max(C1, C2);
        }
        C2 = startM2 + p2[j];
        Lmax = max(Lmax, C2 - d[j]);
    }
    return Lmax;
}

/* =========================================================
   DFS RECURSIVE ENGINE
   ========================================================= */

void branchAndBoundDFS(
    int level, 
    unsigned int assigned_mask, 
    int C1, 
    int C2, 
    int lastBreakEnd2, 
    int current_Lmax,
    vector<int>& current_seq, 
    int n, 
    const vector<int>& p1, 
    const vector<int>& p2, 
    const vector<int>& d, 
    int tau, 
    int break_duration, 
    int& bestLmax, 
    vector<int>& bestSequence) 
{
    // Base Case: A complete valid sequence has been built
    if (level == n) {
        if (current_Lmax < bestLmax) {
            bestLmax = current_Lmax;
            bestSequence = current_seq;
        }
        return;
    }

    // Try branching out to every unassigned job one-by-one
    for (int j = 0; j < n; j++) {
        if (!(assigned_mask & (1U << j))) {
            
            // Calculate exact schedules for this specific branch option
            int next_C1 = C1 + p1[j];
            int next_C2 = C2;
            int next_lastBreakEnd = lastBreakEnd2;
            int startM2 = max(next_C1, next_C2);

            if (startM2 + p2[j] - next_lastBreakEnd > tau) {
                int breakStart = max(next_C2, startM2 - break_duration);
                if (breakStart - next_lastBreakEnd > tau) {
                    breakStart = next_lastBreakEnd + tau;
                }
                next_C2 = breakStart + break_duration;
                next_lastBreakEnd = next_C2;
                startM2 = max(next_C1, next_C2);
            }

            next_C2 = startM2 + p2[j];
            int next_Lmax = max(current_Lmax, next_C2 - d[j]);

            // Calculate the lower bound for this step ahead
            unsigned int next_mask = assigned_mask | (1U << j);
            int child_bound = calculateBound(next_mask, n, next_C2, next_Lmax, p2, d);

            // PRUNING STEP: If the bound matches or beats our EDD/global best, reject completely
            if (child_bound < bestLmax) {
                current_seq.push_back(j); // Step forward
                
                branchAndBoundDFS(level + 1, next_mask, next_C1, next_C2, next_lastBreakEnd, next_Lmax,
                                  current_seq, n, p1, p2, d, tau, break_duration, bestLmax, bestSequence);
                
                current_seq.pop_back();  // Backtrack (clean up memory state)
            }
        }
    }
}

/* =========================================================
   OUTPUT GENERATION LAYER (UNCHANGED)
   ========================================================= */

struct Solution {
    int lmax;
    vector<int> sequence;
    vector<string> schedule;
};

vector<string> generateScheduleLog(const vector<int>& seq, const vector<int>& p1, const vector<int>& p2, int tau, int break_duration) {
    vector<string> log;
    int C1 = 0, C2 = 0, lastBreakEnd2 = 0;

    for (int j : seq) {
        int startM1 = C1;
        int endM1 = startM1 + p1[j];
        C1 = endM1;
        log.push_back("Maszyna 1 - Zadanie " + to_string(j + 1) + ": [" + to_string(startM1) + " -> " + to_string(endM1) + "]");

        int startM2 = max(C1, C2);
        if (startM2 + p2[j] - lastBreakEnd2 > tau) {
            int breakStart = max(C2, startM2 - break_duration);
            if (breakStart - lastBreakEnd2 > tau) {
                breakStart = lastBreakEnd2 + tau;
            }
            int breakEnd = breakStart + break_duration;
            log.push_back("Przerwa (niedostepnosc): [" + to_string(breakStart) + " -> " + to_string(breakEnd) + "]");
            C2 = breakEnd;
            lastBreakEnd2 = breakEnd;
            startM2 = max(C1, C2);
        }
        int nextC2 = startM2 + p2[j];
        log.push_back("Maszyna 2 - Zadanie " + to_string(j + 1) + ": [" + to_string(startM2) + " -> " + to_string(nextC2) + "]");
        C2 = nextC2;
    }
    return log;
}

Solution branchAndBound(
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    int tau,
    int break_duration)
{
    int n = p1.size();
    
    // 1. Run the Heuristic immediately to initialize our cutoff bound
    vector<int> bestSequence(n);
    int bestLmax = getHeuristicUpperBound(n, p1, p2, d, tau, break_duration, bestSequence);

    // 2. Begin Memory-Safe Deep Search
    vector<int> current_seq;
    current_seq.reserve(n);
    
    branchAndBoundDFS(0, 0, 0, 0, 0, INT_MIN, current_seq, n, p1, p2, d, tau, break_duration, bestLmax, bestSequence);

    // 3. Post-processing matching original presentation layer
    vector<string> bestSchedule = generateScheduleLog(bestSequence, p1, p2, tau, break_duration);
    return {bestLmax, bestSequence, bestSchedule};
}

/* =========================================================
   MAIN PRESENTATION LAYER (UNCHANGED)
   ========================================================= */

int main(int argc, char* argv[]) {
    bool long_output = false;
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " instance.txt [--long]\n";
        return 1;
    }
    if (argc == 3 && string(argv[2]) == "--long") {
        long_output = true;
    }

    vector<int> p1, p2, d;
    int tau, break_duration;
    if (!readInstance(argv[1], p1, p2, d, tau, break_duration)) return 1;

    auto start = chrono::high_resolution_clock::now();
    Solution sol = branchAndBound(p1, p2, d, tau, break_duration);
    auto stop = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::microseconds>(stop - start);

    if(!long_output){
        cout << "Lmax = " << sol.lmax << "\n";
        cout << "Czas: " << duration.count() << " us\n";
        return 0;
    }

    cout << "================= INSTANCJA =================\n";
    cout << "p1: "; for (size_t i = 0; i < p1.size(); i++) cout << p1[i] << (i + 1 == p1.size() ? "" : " ");
    cout << "\np2: "; for (size_t i = 0; i < p2.size(); i++) cout << p2[i] << (i + 1 == p2.size() ? "" : " ");
    cout << "\nd : "; for (size_t i = 0; i < d.size(); i++) cout << d[i] << (i + 1 == d.size() ? "" : " ");
    cout << "\ntau: " << tau << ", przerwa: " << break_duration << "\n\n";
    cout << "Lmax = " << sol.lmax << "\nCzas: " << duration.count() << " us\n\n";

    cout << "================= WYNIKI =================\n------------------------------------------\nKolejnosc zadan: ";
    for (size_t i = 0; i < sol.sequence.size(); i++) cout << sol.sequence[i] + 1 << (i + 1 == sol.sequence.size() ? "" : " -> ");

    cout << "\n------------------------------------------\nHarmonogram pracy na Maszynie 1:\n";
    for (const string& s : sol.schedule) if (s.find("Maszyna 1") != string::npos) cout << "  " << s << "\n";

    cout << "------------------------------------------\nHarmonogram pracy na Maszynie 2:\n";
    for (const string& s : sol.schedule) if (s.find("Maszyna 2") != string::npos || s.find("Przerwa") != string::npos) cout << "  " << s << "\n";

    cout << "==========================================\n";
    return 0;
}
