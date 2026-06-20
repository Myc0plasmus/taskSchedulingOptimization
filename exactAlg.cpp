#include <bits/stdc++.h>
using namespace std;

class Node {
public:
    vector<int> sequence;    
    vector<bool> assigned;  
    int level;              
    int C1, C2;              
    int lastBreakEnd2; // Tracks the absolute time the last break ended (or 0 initially)
    int Lmax;                
    int bound;              
    vector<string> schedule_log;

    Node(int n) {
        assigned.assign(n, false);
        level = 0;
        C1 = C2 = 0;
        lastBreakEnd2 = 0;
        Lmax = INT_MIN;
        bound = 0;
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
    for (int i = 0; i < n; i++)
        fin >> p1[i];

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
    for (int i = 0; i < n; i++)
        fin >> d[i];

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

int calculateBound(Node* node, vector<int>& p2, vector<int>& d) {
    int lb = node->Lmax;
    for (int i = 0; i < p2.size(); i++) {
        if (!node->assigned[i]) {
            int completion = node->C2 + p2[i];
            lb = max(lb, completion - d[i]);
        }
    }
    return lb;
}

struct comp {
    bool operator()(Node* a, Node* b) {
        return a->bound > b->bound;
    }
};

struct Solution {
    int lmax;
    vector<int> sequence;
    vector<string> schedule;
};

Solution branchAndBound(
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    int tau,
    int break_duration)
{
    int n = p1.size();
    priority_queue<Node*, vector<Node*>, comp> pq;

    Node* root = new Node(n);
    root->bound = calculateBound(root, p2, d);
    pq.push(root);

    int bestLmax = INT_MAX;
    vector<int> bestSequence;
    vector<string> bestSchedule;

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
                bestSequence = cur->sequence;
                bestSchedule = cur->schedule_log;
            }
            delete cur;
            continue;
        }

        for (int j = 0; j < n; j++) {
            if (!cur->assigned[j]) {

                Node* child = new Node(n);
                child->sequence = cur->sequence;
                child->assigned = cur->assigned;
                child->level = cur->level;
                child->Lmax = cur->Lmax;
                child->schedule_log = cur->schedule_log;

                child->sequence.push_back(j);
                child->assigned[j] = true;
                child->level++;

                // ======================
                // MASZYNA 1
                // ======================
                int startM1 = cur->C1;
                int endM1 = startM1 + p1[j];
                child->C1 = endM1;

               child->schedule_log.push_back(
                    "Maszyna 1 - Zadanie " + to_string(j + 1) +
                    ": [" + to_string(startM1) + " -> " + to_string(endM1) +"]"
                );

                // ======================
                // MASZYNA 2
                // ======================
                int current_C2 = cur->C2;
                int current_lastBreakEnd = cur->lastBreakEnd2;

                // If the time from the last break till the start of the job 
                // (or job end) exceeds tau, we must insert a break.
                int startM2 = max(child->C1, current_C2);

                if (startM2 + p2[j] - current_lastBreakEnd > tau) {
                    // Place break immediately before the job or as late as possible 
                    // within the allowed interval. A clean implementation places it 
                    // right before the job starts, or at current_C2 if forced.
                    int breakStart = max(current_C2, startM2 - break_duration);
                    
                    // Ensure break doesn't violate tau limit from previous break
                    if (breakStart - current_lastBreakEnd > tau) {
                        breakStart = current_lastBreakEnd + tau;
                    }
                    
                    int breakEnd = breakStart + break_duration;

                    child->schedule_log.push_back(
                        "Przerwa (niedostepnosc): [" +
                        to_string(breakStart) + " -> " +
                        to_string(breakEnd) + "]"
                    );

                    current_C2 = breakEnd;
                    current_lastBreakEnd = breakEnd;
                    startM2 = max(child->C1, current_C2);
                }

                int nextC2 = startM2 + p2[j];

                child->schedule_log.push_back(
                    "Maszyna 2 - Zadanie " + to_string(j + 1) +
                    ": [" + to_string(startM2) + " -> " +
                    to_string(nextC2) + "]"
                );

                int L = nextC2 - d[j];

                child->C2 = nextC2;
                child->lastBreakEnd2 = current_lastBreakEnd;
                child->Lmax = max(cur->Lmax, L);
                child->bound = calculateBound(child, p2, d);

                if (child->bound < bestLmax)
                    pq.push(child);
                else
                    delete child;
            }
        }

        delete cur;
    }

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

    if (!readInstance(argv[1], p1, p2, d, tau, break_duration))
        return 1;

    auto start = chrono::high_resolution_clock::now();
    Solution sol = branchAndBound(p1, p2, d, tau, break_duration);
    auto stop = chrono::high_resolution_clock::now();

    auto duration =
        chrono::duration_cast<chrono::microseconds>(stop - start);

    if(!long_output){
        cout << "Lmax = " << sol.lmax << "\n";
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
    cout << "Lmax = " << sol.lmax << "\n";
    cout << "Czas: " << duration.count() << " us\n";
    cout << "\n";

    cout << "================= WYNIKI =================\n";


    cout << "------------------------------------------\n";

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
