#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <random>      
#include <chrono>    
#include <queue>
using namespace std;

struct Node { int r, c; double g, f; bool operator>(Node const& o) const { return f > o.f; } };
struct Parent { int pr, pc; };

int dr[8] = { -1, 1, 0, 0, -1, -1, 1, 1 };
int dc[8] = { 0, 0, -1, 1, -1, 1, -1, 1 };
double moveCost[8] = { 1.0, 1.0, 1.0, 1.0, sqrt(2), sqrt(2), sqrt(2), sqrt(2) };

bool inBounds(int r, int c, int R, int C) { return r >= 0 && r < R && c >= 0 && c < C; }

double heuristicEuclid(int r1, int c1, int r2, int c2, double cell_size) {
    double dr = double(r1 - r2), dc = double(c1 - c2);
    return sqrt(dr * dr + dc * dc) * cell_size;
}

int main() {
    int R = 20, C = 30;
    double cell_size = 20.0;  
    vector<vector<int>> grid(R, vector<int>(C, 0));

    mt19937 rng(123);
    uniform_int_distribution<int> dist(0, 99);
    for (int i = 0;i < R;i++)
        for (int j = 0;j < C;j++)
            if (dist(rng) < 20) grid[i][j] = 1;

    int sr = 0, sc = 0, er = R - 1, ec = C - 1;
    grid[sr][sc] = grid[er][ec] = 0;

    const double INF = 1e18;
    vector<vector<double>> g(R, vector<double>(C, INF));
    vector<vector<bool>> closed(R, vector<bool>(C, false));
    vector<vector<Parent>> parent(R, vector<Parent>(C, { -1,-1 }));
    auto cmp = [](const Node& a, const Node& b) {return a.f > b.f;};
    priority_queue<Node, vector<Node>, decltype(cmp)> open(cmp);

    g[sr][sc] = 0.0;
    open.push({ sr,sc,0.0,heuristicEuclid(sr,sc,er,ec,1.0) });
    bool found = false;
    while (!open.empty()) {
        Node cur = open.top();open.pop();
        if (closed[cur.r][cur.c]) continue;
        closed[cur.r][cur.c] = true;
        if (cur.r == er && cur.c == ec) { found = true;break; }
        for (int k = 0;k < 8;k++) {
            int nr = cur.r + dr[k], nc = cur.c + dc[k];
            if (!inBounds(nr, nc, R, C) || grid[nr][nc] == 1)continue;
            double step = moveCost[k];
            double tg = g[cur.r][cur.c] + step;
            if (tg < g[nr][nc]) {
                g[nr][nc] = tg;
                parent[nr][nc] = { cur.r,cur.c };
                open.push({ nr,nc,tg,tg + heuristicEuclid(nr,nc,er,ec,1.0) });
            }
        }
    }

    vector<pair<int, int>> path;
    if (found) {
        int cr = er, cc = ec;
        while (!(cr == sr && cc == sc)) {
            path.push_back({ cr,cc });
            Parent p = parent[cr][cc];
            cr = p.pr;cc = p.pc;
        }
        path.push_back({ sr,sc });
        reverse(path.begin(), path.end());
    }

    sf::RenderWindow window(sf::VideoMode(C * cell_size, R * cell_size), "GPS Simulator (SFML)");
    window.setFramerateLimit(60);

    size_t pathIndex = 0;
    sf::Clock clock;
    float stepDelay = 0.2f;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        if (found && clock.getElapsedTime().asSeconds() > stepDelay && pathIndex < path.size() - 1) {
            pathIndex++;
            clock.restart();
        }

        window.clear(sf::Color::White);

        for (int i = 0;i < R;i++) {
            for (int j = 0;j < C;j++) {
                sf::RectangleShape cell(sf::Vector2f(cell_size - 1, cell_size - 1));
                cell.setPosition(j * cell_size, i * cell_size);
                if (i == sr && j == sc) cell.setFillColor(sf::Color::Green);
                else if (i == er && j == ec) cell.setFillColor(sf::Color::Red);
                else if (grid[i][j] == 1) cell.setFillColor(sf::Color(100, 100, 100));
                else cell.setFillColor(sf::Color(230, 230, 230));
                window.draw(cell);
            }
        }

        sf::VertexArray lines(sf::LineStrip, path.size());
        for (size_t i = 0;i < path.size();++i) {
            lines[i].position = sf::Vector2f(path[i].second * cell_size + cell_size / 2, path[i].first * cell_size + cell_size / 2);
            lines[i].color = sf::Color::Blue;
        }
        window.draw(lines);
        if (found) {
            int r = path[pathIndex].first, c = path[pathIndex].second;
            sf::CircleShape car(cell_size / 3);
            car.setFillColor(sf::Color::Magenta);
            car.setPosition(c * cell_size + cell_size / 6, r * cell_size + cell_size / 6);
            window.draw(car);
        }

        window.display();
    }

    return 0;
}
