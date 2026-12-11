#include <iostream>
#include <vector>
#include <queue>
#include <set>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <thread>
#include <chrono>
#include <random>
#include <functional>
#include <algorithm>
#include <string>

using namespace std;

struct Node {
    int r, c;
    double g, f;
    bool operator>(Node const& o) const { return f > o.f; }
};

struct Parent { int pr, pc; };

int dr[8] = { -1, 1, 0, 0, -1, -1, 1, 1 };
int dc[8] = { 0, 0, -1, 1, -1, 1, -1, 1 };
double moveCost[8] = { 1.0, 1.0, 1.0, 1.0, sqrt(2), sqrt(2), sqrt(2), sqrt(2) };

double heuristicEuclid(int r1, int c1, int r2, int c2, double cell_size) {
    double dr = double(r1 - r2);
    double dc = double(c1 - c2);
    return sqrt(dr * dr + dc * dc) * cell_size;
}

void printGrid(const vector<vector<int>>& grid, int sr, int sc, int er, int ec,
    const set<pair<int, int>>& pathSet, int curR = -1, int curC = -1) {
    int R = grid.size(), C = grid[0].size();
    for (int i = 0; i < R; ++i) {
        for (int j = 0; j < C; ++j) {
            if (i == sr && j == sc) { cout << "S "; continue; }
            if (i == er && j == ec) { cout << "E "; continue; }
            if (i == curR && j == curC) { cout << "O "; continue; }
            if (grid[i][j] == 1) cout << "# ";
            else if (pathSet.count({ i,j })) cout << "* ";
            else cout << ". ";
        }
        cout << '\n';
    }
}

bool inBounds(int r, int c, int R, int C) { return r >= 0 && r < R && c >= 0 && c < C; }

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cout << "=== Mini GPS Route Simulator (A*) ===\n\n";

    int R = 15, C = 30;
    cout << "Default grid size: " << R << " rows x " << C << " cols.\n";
    cout << "You can press Enter to accept defaults or input new values.\n";
    cout << "Enter rows cols: ";
    string line;
    getline(cin, line);
    if (!line.empty()) {
        stringstream ss(line);
        if (!(ss >> R >> C)) {
            cout << "Invalid input, using defaults.\n";
            R = 15; C = 30;
        }
    }
    vector<vector<int>> grid(R, vector<int>(C, 0));
    cout << "Choose obstacle mode: (0) none  (1) random  (2) manual\nEnter 0/1/2: ";
    int mode = 1;
    getline(cin, line);
    if (!line.empty()) mode = stoi(line);

    if (mode == 1) {
        cout << "Enter obstacle density (0-100) percent, default 20: ";
        int density = 20;
        getline(cin, line);
        if (!line.empty()) density = stoi(line);
        std::mt19937 rng(12345);
        std::uniform_int_distribution<int> dist(0, 99);
        for (int i = 0;i < R;i++) for (int j = 0;j < C;j++) {
            if (dist(rng) < density) grid[i][j] = 1;
        }
    }
    else if (mode == 2) {
        cout << "Manual mode: enter obstacle coordinates one per line as: row col\nEnter blank line to stop.\n";
        while (true) {
            cout << "obst> ";
            getline(cin, line);
            if (line.empty()) break;
            stringstream ss(line);
            int rr, cc;
            if (ss >> rr >> cc) {
                if (inBounds(rr, cc, R, C)) grid[rr][cc] = 1;
                else cout << "Out of bounds. Try again.\n";
            }
            else {
                cout << "Invalid format. Try again.\n";
            }
        }
    }
    else {
        cout << "No obstacles.\n";
    }

    int sr = -1, sc = -1, er = -1, ec = -1;
    cout << "Enter START row col (e.g., 0 0): ";
    while (true) {
        getline(cin, line);
        if (line.empty()) { cout << "Using default start (0 0)\n"; sr = 0; sc = 0; break; }
        stringstream ss(line);
        if (ss >> sr >> sc) {
            if (inBounds(sr, sc, R, C) && grid[sr][sc] == 0) break;
            else cout << "Invalid or blocked. Enter free cell: ";
        }
        else cout << "Try again: ";
    }
    cout << "Enter END row col (e.g., " << R - 1 << " " << C - 1 << "): ";
    while (true) {
        getline(cin, line);
        if (line.empty()) { cout << "Using default end (" << R - 1 << " " << C - 1 << ")\n"; er = R - 1; ec = C - 1; break; }
        stringstream ss(line);
        if (ss >> er >> ec) {
            if (inBounds(er, ec, R, C) && grid[er][ec] == 0) break;
            else cout << "Invalid or blocked. Enter free cell: ";
        }
        else cout << "Try again: ";
    }
    cout << "Enter length per grid cell (meters). Default 10: ";
    double cell_size = 10.0;
    getline(cin, line);
    if (!line.empty()) cell_size = stod(line);

    cout << "Enter travel speed (km/h) for ETA calculation. Default 15 km/h: ";
    double speed_kmh = 15.0;
    getline(cin, line);
    if (!line.empty()) speed_kmh = stod(line);
    double speed_mps = speed_kmh * 1000.0 / 3600.0;

    const double INF = 1e18;
    vector<vector<double>> g(R, vector<double>(C, INF));
    vector<vector<bool>> closed(R, vector<bool>(C, false));
    vector<vector<Parent>> parent(R, vector<Parent>(C, { -1,-1 }));

    auto cmp = [](const Node& a, const Node& b) { return a.f > b.f; };
    priority_queue<Node, vector<Node>, function<bool(const Node&, const Node&)>> open(cmp);

    g[sr][sc] = 0.0;
    double h0 = heuristicEuclid(sr, sc, er, ec, cell_size);
    open.push({ sr, sc, 0.0, h0 });

    bool found = false;
    while (!open.empty()) {
        Node cur = open.top(); open.pop();
        if (closed[cur.r][cur.c]) continue;
        closed[cur.r][cur.c] = true;

        if (cur.r == er && cur.c == ec) { found = true; break; }

        for (int k = 0;k < 8;k++) {
            int nr = cur.r + dr[k], nc = cur.c + dc[k];
            if (!inBounds(nr, nc, R, C)) continue;
            if (grid[nr][nc] == 1) continue;
            double step_cost = moveCost[k] * cell_size;
            double tentative_g = g[cur.r][cur.c] + step_cost;
            if (tentative_g < g[nr][nc]) {
                g[nr][nc] = tentative_g;
                parent[nr][nc] = { cur.r, cur.c };
                double f = tentative_g + heuristicEuclid(nr, nc, er, ec, cell_size);
                open.push({ nr, nc, tentative_g, f });
            }
        }
    }

    if (!found) {
        cout << "\nNo path found between start and end (blocked or unreachable).\n";
        return 0;
    }

    vector<pair<int, int>> path;
    int cr = er, cc = ec;
    while (!(cr == sr && cc == sc)) {
        path.push_back({ cr,cc });
        Parent p = parent[cr][cc];
        cr = p.pr; cc = p.pc;
    }
    path.push_back({ sr,sc });
    reverse(path.begin(), path.end());
    double total_m = 0.0;
    for (size_t i = 1;i < path.size();++i) {
        int r1 = path[i - 1].first, c1 = path[i - 1].second;
        int r2 = path[i].first, c2 = path[i].second;
        double drf = double(r1 - r2), dcf = double(c1 - c2);
        double dist = sqrt(drf * drf + dcf * dcf) * cell_size;
        total_m += dist;
    }
    double total_km = total_m / 1000.0;
    double eta_seconds = (speed_mps > 0.0) ? (total_m / speed_mps) : 0.0;
    auto formatTime = [&](double secs)->string {
        int s = int(round(secs));
        int h = s / 3600; s %= 3600;
        int m = s / 60; s %= 60;
        stringstream ss;
        if (h > 0) ss << h << "h ";
        if (m > 0) ss << m << "m ";
        ss << s << "s";
        return ss.str();
        };

    cout << "\n=== Path found ===\n";
    cout << "Path length (meters): " << fixed << setprecision(2) << total_m << "\n";
    cout << "Path length (km): " << fixed << setprecision(3) << total_km << "\n";
    cout << "Estimated travel time at " << speed_kmh << " km/h: " << formatTime(eta_seconds) << "\n";

    set<pair<int, int>> pathSet;
    for (auto& p : path) pathSet.insert(p);

    cout << "\nFull path coordinates (r c):\n";
    for (auto& p : path) cout << "(" << p.first << "," << p.second << ") ";
    cout << "\n\nInitial grid with path (*):\n";
    printGrid(grid, sr, sc, er, ec, pathSet);

    cout << "\nDo live simulation? (y/n) [default y]: ";
    getline(cin, line);
    if (!line.empty() && (line[0] == 'n' || line[0] == 'N')) {
        cout << "Simulation skipped.\n";
        return 0;
    }

    cout << "Enter step delay in ms [default 300]: ";
    int delay_ms = 300;
    getline(cin, line);
    if (!line.empty()) delay_ms = stoi(line);

    cout << "\nStarting live movement simulation. Press Ctrl+C to stop.\n\n";
    for (size_t i = 0;i < path.size();++i) {
        system("cls");
        cout << "Step " << i << " / " << (path.size() - 1) << "\n";
        set<pair<int, int>> shown;
        for (size_t j = i + 1;j < path.size();++j) shown.insert(path[j]);
        int curR = path[i].first, curC = path[i].second;
        printGrid(grid, sr, sc, er, ec, shown, curR, curC);

        double dist_so_far = 0.0;
        for (size_t j = 1;j <= i;j++) {
            int r1 = path[j - 1].first, c1 = path[j - 1].second;
            int r2 = path[j].first, c2 = path[j].second;
            dist_so_far += sqrt((r1 - r2) * (double)(r1 - r2) + (c1 - c2) * (double)(c1 - c2)) * cell_size;
        }
        double remaining = total_m - dist_so_far;
        double est_rem_sec = (speed_mps > 0.0) ? (remaining / speed_mps) : 0.0;
        cout << "\nDistance covered: " << fixed << setprecision(1) << dist_so_far << " m"
            << "    Remaining: " << fixed << setprecision(1) << remaining << " m\n";
        cout << "ETA remaining (at " << speed_kmh << " km/h): " << formatTime(est_rem_sec) << "\n";

        this_thread::sleep_for(chrono::milliseconds(delay_ms));
    }

    cout << "\nReached destination!\n";
    return 0;
}
