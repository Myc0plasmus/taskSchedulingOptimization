#include <bits/stdc++.h>
using namespace std;

struct Interval {
    int start, end;
};

class Node {
public:
    vector<int> sequence;    
    vector<bool> assigned;  
    int level;              
    int C1, C2;              
    int Lmax;                
    int bound;              

    Node(int n) {
        assigned.assign(n, false);
        level = 0;
        C1 = C2 = 0;
        Lmax = INT_MIN;
        bound = 0;
    }
};

bool readInstance(
    const string& filename,
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    vector<Interval>& breaks)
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

    int numBreaks;

    fin >> tag >> numBreaks;   // BREAKS k

    if (tag != "BREAKS")
        return false;

    breaks.resize(numBreaks);

    for (int i = 0; i < numBreaks; i++) {
        fin >> breaks[i].start >> breaks[i].end;
    }

    return true;
}

int adjustForBreaks(int time, int duration, vector<Interval>& breaks) {
    bool adjusted = true;
    while (adjusted) {
        adjusted = false;

        for (int i = 0; i < breaks.size(); i++) {
            auto &b = breaks[i];

            if ((time < b.end && time + duration > b.start) ||
                (time >= b.start && time < b.end)) {
                time = b.end;
                adjusted = true;
            }
        }
    }
    return time;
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
        return a->bound > b->bound; // Kolejka priorytetowa przetwarza najpierw najmniejsze bound
    }
};

int branchAndBound(vector<int>& p1, vector<int>& p2, vector<int>& d, vector<Interval>& breaks) {
    int n = p1.size();
    priority_queue<Node*, vector<Node*>, comp> pq;
   
    Node* root = new Node(n);
    root->bound = calculateBound(root, p2, d);
    pq.push(root);
   
    int bestLmax = INT_MAX;
   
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
               
                child->sequence.push_back(j);
                child->assigned[j] = true;
                child->level++;
               
               
                int C1 = cur->C1 + p1[j];
               
               
                int startM2 = max(C1, cur->C2);
                startM2 = adjustForBreaks(startM2, p2[j], breaks);
                int C2 = startM2 + p2[j];
               
               
                int L = C2 - d[j];
               
                child->C1 = C1;
                child->C2 = C2;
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
    return bestLmax;
}

int main(int argc, char* argv[]) {
	if (argc < 2 || argc > 3) {
        cerr << "Usage: "
             << argv[0]
             << " instance.txt [iterations]\n";
        return 1;
    }

    string filename = argv[1];

    int iterations = 10; // default

    if (argc == 3) {
        iterations = atoi(argv[2]);

        if (iterations <= 0) {
            cerr << "Iterations must be positive.\n";
            return 1;
        }
    }

    vector<int> p1;
    vector<int> p2;
    vector<int> d;
    vector<Interval> breaks;

    if (!readInstance(filename, p1, p2, d, breaks))
        return 1;
	
	cout<<"p1:"<<endl;
	for(int i : p1)
		cout<<i<<" ";
	cout<<endl;

	cout<<"p2:"<<endl;
	for(int i : p2)
		cout<<i<<" ";
	cout<<endl;

	cout<<"d:"<<endl;
	for(int i : d)
		cout<<i<<" ";
	cout<<endl;

	cout<<"breaks:"<<endl;
	for(Interval r : breaks)
		cout<<r.start<<" "<<r.end<<endl;
	cout<<endl;




    long long total_time = 0;
    int result = 0;

    for (int i = 0; i < iterations; i++) {
        auto start = chrono::high_resolution_clock::now();
        result = branchAndBound(p1, p2, d, breaks);
        auto stop = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::microseconds>(stop - start);
        total_time += duration.count();
    }
   
    double avg_time = (double)total_time / iterations;
    cout << "Lmax = " << result << endl;
    cout << "Sredni czas (10 uruchomien): " << avg_time << " us" << endl;
   
    return 0;
}
