#include <bits/stdc++.h>
using namespace std;

class Node {
public:
    vector<int> sequence;    
    vector<bool> assigned;  
    int level;              
    int C1, C2;              
    int workSinceLastBreak2; // Czas ciągłej pracy na M2 od ostatniej przerwy
    int Lmax;                
    int bound;              
    vector<string> schedule_log;

    Node(int n) {
        assigned.assign(n, false);
        level = 0;
        C1 = C2 = 0;
        workSinceLastBreak2 = 0;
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

    fin >> tag >> n;     // JOBS 6

    if (tag != "JOBS") {
        cerr << "Expected JOBS section\n";
        return false;
    }

    fin >> tag;          // P1
    if (tag != "P1") return false;

    p1.resize(n);
    for (int i = 0; i < n; i++)
        fin >> p1[i];

    fin >> tag;          // P2
    if (tag != "P2") return false;

    p2.resize(n);
    for (int i = 0; i < n; i++)
        fin >> p2[i];

    fin >> tag;          // D
    if (tag != "D") return false;

    d.resize(n);
    for (int i = 0; i < n; i++)
        fin >> d[i];

    fin >> tag;          // D
    if (tag != "Tau") return false;

	fin >> tau;

    fin >> tag;          // D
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

Solution branchAndBound(vector<int>& p1, vector<int>& p2, vector<int>& d, int tau, int break_duration) {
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
               
                // Maszyna 1
                int C1 = cur->C1 + p1[j];
               
                // Maszyna 2
                int startM2 = max(C1, cur->C2);
                int idleTime = startM2 - cur->C2;
                int currentWorkBeforeJob = cur->workSinceLastBreak2;
               
                // Jeśli naturalny czas bezczynności (oczekiwanie na M1) był na tyle długi,
                // że maszyna mogła odbyć przerwę, resetujemy licznik ciągłej pracy.
                if (idleTime >= break_duration) {
                    currentWorkBeforeJob = 0;
                }

                int nextC2 = startM2;
                int nextWork = currentWorkBeforeJob + p2[j];

                // Sprawdzenie limitu ciągłej pracy tau
                if (nextWork > tau) {
                    int breakStart = startM2;
                    int breakEnd = startM2 + break_duration;
                   
                    // Odnotowanie okresu niedostępności w logu
                    child->schedule_log.push_back("Przerwa (Okres niedostepnosci): [" + to_string(breakStart) + " -> " + to_string(breakEnd) + "]");
                   
                    // Zadanie rozpoczyna się dopiero po zakończeniu okresu niedostępności
                    nextC2 = breakEnd + p2[j];
                    nextWork = p2[j]; // Licznik się resetuje i wynosi tyle, ile trwa to zadanie
                   
                    child->schedule_log.push_back("Zadanie " + to_string(j + 1) + ": [" + to_string(breakEnd) + " -> " + to_string(nextC2) + "]");
                } else {
                    nextC2 = startM2 + p2[j];
                    child->schedule_log.push_back("Zadanie " + to_string(j + 1) + ": [" + to_string(startM2) + " -> " + to_string(nextC2) + "]");
                }
               
                int L = nextC2 - d[j];
               
                child->C1 = C1;
                child->C2 = nextC2;
                child->workSinceLastBreak2 = nextWork;
                child->Lmax = max(cur->Lmax, L);
                child->bound = calculateBound(child, p2, d);
               
                if (child->bound < bestLmax) {
                    pq.push(child);
                } else {
                    delete child;
                }
            }
        }
        delete cur;
    }
    return {bestLmax, bestSequence, bestSchedule};
}

int main(int argc, char* argv[]) {

	if (argc != 2) {
        cerr << "Usage: " << argv[0] << " instance.txt\n";
        return 1;
    }

    vector<int> p1;
    vector<int> p2;
    vector<int> d;
    int tau;              // Maksymalny czas pracy bez przerwy
    int break_duration;   // Długość trwania okresu niedostępności (przerwy)

    if (!readInstance(argv[1], p1, p2, d, tau, break_duration))
        return 1;

    Solution sol = branchAndBound(p1, p2, d, tau, break_duration);
   
    // Pomiar średniego czasu (10 uruchomień) dla zachowania logiki testowej
    long long total_time = 0;
    int iterations = 10;
    for (int i = 0; i < iterations; i++) {
        auto start = chrono::high_resolution_clock::now();
        branchAndBound(p1, p2, d, tau, break_duration);
        auto stop = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::microseconds>(stop - start);
		cout<<duration.count()<<endl;
        total_time += duration.count();
    }
    double avg_time = (double)total_time / iterations;
   
    // Wyświetlanie kompletnych wyników
    cout << "================= WYNIKI =================" << endl;
    cout << "Parametry -> tau: " << tau << ", dlugosc przerwy: " << break_duration << endl;
    cout << "Optymalne Lmax = " << sol.lmax << endl;
    cout << "Sredni czas obliczen (10 uruchomien): " << avg_time << " us" << endl;
    cout << "------------------------------------------" << endl;
   
    cout << "Optymalna kolejnosc zadan: ";
    for (int i = 0; i < sol.sequence.size(); i++) {
        cout << sol.sequence[i] + 1 << (i == sol.sequence.size() - 1 ? "" : " -> ");
    }
    cout << "\n------------------------------------------" << endl;
   
    cout << "Harmonogram pracy na Maszynie 2:" << endl;
    for (const string& log : sol.schedule) {
        cout << "  " << log << endl;
    }
    cout << "==========================================" << endl;
   
    return 0;
}
