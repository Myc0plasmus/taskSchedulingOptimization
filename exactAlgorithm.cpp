#include <bits/stdc++.h>
using namespace std;

class Node {
public:
    unsigned int assigned_mask; 
    int level;              
    int C1, C2;              
    int lastBreakEnd2; 
    int Lmax;                
    int bound;              
    int last_job;               
    Node* parent;               

    Node() {
        assigned_mask = 0;
        level = 0;
        C1 = C2 = 0;
        lastBreakEnd2 = 0;
        Lmax = INT_MIN;
        bound = 0;
        last_job = -1;
        parent = nullptr;
    }
};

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

// Memory-saving structural tiebreaker: Favors deeper levels to find complete solutions quickly
struct comp {
    bool operator()(Node* a, Node* b) {
        if (a->bound != b->bound)
            return a->bound > b->bound;
        return a->level < b->level; 
    }
};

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

// Quick greedy EDD computation to bound allocations from the start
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

Solution branchAndBound(
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    int tau,
    int break_duration)
{
    int n = p1.size();
    priority_queue<Node*, vector<Node*>, comp> pq;

    // Set initial realistic best upper bound using EDD sequence
    vector<int> bestSequence(n);
    int bestLmax = getHeuristicUpperBound(n, p1, p2, d, tau, break_duration, bestSequence);

    Node* root = new Node();
    root->bound = calculateBound(0, n, 0, INT_MIN, p2, d);
    pq.push(root);

    Node* bestLeaf = nullptr;

    while (!pq.empty()) {
        Node* cur = pq.top();
        pq.pop();

        if (cur->bound >= bestLmax) {
            delete cur; 
            continue;
        }

        if (cur->level == n) {
            if (cur->Lmax < bestLmax) {
                bestLmax = cur->Lmax;
                bestLeaf = cur;
            }
            continue;
        }

        for (int j = 0; j < n; j++) {
            if (!(cur->assigned_mask & (1U << j))) {
                int child_C1 = cur->C1 + p1[j];
                int current_C2 = cur->C2;
                int current_lastBreakEnd = cur->lastBreakEnd2;
                int startM2 = max(child_C1, current_C2);

                if (startM2 + p2[j] - current_lastBreakEnd > tau) {
                    int breakStart = max(current_C2, startM2 - break_duration);
                    if (breakStart - current_lastBreakEnd > tau) {
                        breakStart = current_lastBreakEnd + tau;
                    }
                    current_C2 = breakStart + break_duration;
                    current_lastBreakEnd = current_C2;
                    startM2 = max(child_C1, current_C2);
                }

                int child_C2 = startM2 + p2[j];
                int child_Lmax = max(cur->Lmax, child_C2 - d[j]);
                unsigned int child_mask = cur->assigned_mask | (1U << j);
                int child_bound = calculateBound(child_mask, n, child_C2, child_Lmax, p2, d);

                // Prune node before allocating it to memory
                if (child_bound < bestLmax) {
                    Node* child = new Node();
                    child->parent = cur;
                    child->last_job = j;
                    child->assigned_mask = child_mask;
                    child->level = cur->level + 1;
                    child->C1 = child_C1;
                    child->C2 = child_C2;
                    child->lastBreakEnd2 = current_lastBreakEnd;
                    child->Lmax = child_Lmax;
                    child->bound = child_bound;
                    pq.push(child);
                }
            }
        }
    }

    if (bestLeaf) {
        Node* temp = bestLeaf;
        for (int i = n - 1; i >= 0; i--) {
            if (temp) {
                bestSequence[i] = temp->last_job;
                temp = temp->parent;
            }
        }
    }

    vector<string> bestSchedule = generateScheduleLog(bestSequence, p1, p2, tau, break_duration);
    return {bestLmax, bestSequence, bestSchedule};
}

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
