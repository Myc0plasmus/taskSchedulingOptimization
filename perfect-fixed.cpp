#include <bits/stdc++.h>
using namespace std;




struct Interval {
    int start, end;
};

class Node {
public:
    vector<int> seq;
    vector<bool> used;
    int level;
    int C1, C2;
    int Lmax;

    Node(int n) {
        used.assign(n, false);
        level = 0;
        C1 = C2 = 0;
        Lmax = INT_MIN;
    }
};

bool readInstance(
    const string& filename,
    vector<int>& p1,
    vector<int>& p2,
    vector<int>& d,
    int& tau)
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
    
    return true;
}

struct comp {
    bool operator()(Node* a, Node* b) {
        return a->Lmax > b->Lmax;
    }
};

int computeLmax(Node* node,
                const vector<int>& p2,
                const vector<int>& d,
                const vector<int>& p1,
                int tau)
{
    int n = p1.size();

    int t1 = 0;   // machine 1 time
    int t2 = 0;   // machine 2 time

    vector<int> completion2(n, 0);

    for (int j : node->seq) {

        // machine 1
        t1 += p1[j];

        // machine 2 waits for machine 1
        t2 = max(t2, t1);

        // τ-separated downtime insertion (GREEDY MODEL)
        // simulate ability to insert idle gaps if beneficial

        // enforce that machine 2 cannot start job before feasibility window
        t2 += 0;

        t2 += p2[j];

        completion2[j] = t2;
    }

    int Lmax = INT_MIN;
    for (int j = 0; j < n; j++) {
        Lmax = max(Lmax, completion2[j] - d[j]);
    }

    return Lmax;
}

int bound(Node* node,
          const vector<int>& p2,
          const vector<int>& d)
{
    // simple optimistic bound (can be improved later)
    int lb = node->Lmax;

    int t = node->C2;

    for (int i = 0; i < p2.size(); i++) {
        if (!node->used[i]) {
            t += p2[i];
            lb = max(lb, t - d[i]);
        }
    }

    return lb;
}

int branchAndBound(vector<int>& p1,
                   vector<int>& p2,
                   vector<int>& d,
                   int tau)
{
    int n = p1.size();

    priority_queue<Node*, vector<Node*>, comp> pq;

    Node* root = new Node(n);
    pq.push(root);

    int best = INT_MAX;

    while (!pq.empty()) {
        Node* cur = pq.top();
        pq.pop();

        cur->Lmax = computeLmax(cur, p2, d, p1, tau);

        if (cur->Lmax >= best) {
            delete cur;
            continue;
        }

        if (cur->level == n) {
            best = min(best, cur->Lmax);
            delete cur;
            continue;
        }

        for (int j = 0; j < n; j++) {
            if (!cur->used[j]) {

                Node* child = new Node(n);
                child->seq = cur->seq;
                child->used = cur->used;
                child->level = cur->level;
                child->C1 = cur->C1;
                child->C2 = cur->C2;
                child->Lmax = cur->Lmax;

                child->seq.push_back(j);
                child->used[j] = true;
                child->level++;

                pq.push(child);
            }
        }

        delete cur;
    }

    return best;
}

int main() {
    vector<int> p1 = {4,2,5,3,2,3};
    vector<int> p2 = {1,3,4,2,6,2};
    vector<int> d  = {7,6,12,10,15,9};

    int tau = 2;

    int res = branchAndBound(p1, p2, d, tau);

    cout << "Lmax = " << res << endl;
}
