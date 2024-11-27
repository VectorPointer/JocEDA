#include "Player.hh"

/**
 * Write the name of your player and save this file
 * with the same name and .cc extension.
 */
#define PLAYER_NAME Tortilla

// Inicio de prints ------------------------------------------------
#include <fcntl.h>  // Para O_WRONLY y O_CREAT
#include <unistd.h> // Para open(), write(), close()
template <typename T>
void prints(const T& message) {
    const char* filename = "output.txt";
    ostringstream oss;
    oss << message;
    string message_str = oss.str();  // Obtén el string resulta
    // Abre el archivo en modo de escritura (O_WRONLY) y lo crea si no existe (O_CREAT)
    int fd = open(filename, O_WRONLY | O_CREAT | O_APPEND, 0644); // 0644 es el permiso de archivo

    // Escribe el mensaje en el archivo
    write(fd, message_str.c_str(), message_str.size());

    // Cierra el archivo
    close(fd);
}
// Final de prints -------------------------------------------------

struct PLAYER_NAME : public Player {
  /**
     * Factory: returns a new instance of this class.
     * Do not modify this function.
     */
    static Player* factory() {
        return new PLAYER_NAME;
    }

    /**
     * Types and attributes for your player can be defined here.
     */
    
    // Primer les diagonals per maximitzar distancia
    const vector<Dir> dirsFantasmes = {Up, UL, Left, LD, Down, DR, Right, RU};
    const vector<Dir> dirs = {Up, Down, Left, Right};

    /**
     * Play method, invoked once per each round.
     */

    bool pos_valida(Pos p) {
        if (pos_ok(p) and cell(p).type != Wall) return true;
        return false;
    }

    bool pos_valida(int i, int j) {
        if (pos_ok(i, j) and cell(i, j).type != Wall) return true;
        return false;
    }

    bool pos_buida(Pos p) {
        if (pos_valida(p) and cell(p).id == -1) return true;
        return false;
    }

    bool pos_buida(int i, int j) {
        if (pos_valida(i, j) and cell(i, j).id == -1) return true;
        return false;
    }

    bool pos_ocupada(Pos p) {
        if (pos_valida(p) and cell(p).id != -1) return true;
        return false;
    }
    
    bool pos_ocupada(int i, int j) {
        if (pos_valida(i, j) and cell(i, j).id != -1) return true;
        return false;
    }

    bool pos_ocupada_aliat(Pos p) {
        if (pos_ocupada(p) and cell(p).owner == me()) return true;
        return false;
    }

    bool pos_ocupada_aliat(int i, int j) {
        if (pos_ocupada(i, j) and cell(i, j).owner == me()) return true;
        return false;
    }

    bool pos_conquerida(Pos p) {
        if (pos_valida(p) and cell(p).owner != me()) return true;
        return false;
    }

    bool pos_conquerida(int i, int j) {
        if (pos_valida(i, j) and cell(i, j).owner != me()) return true;
        return false;
    }

    bool pos_no_conquerida(Pos p) {
        if (pos_valida(p) and cell(p).owner == -1) return true;
        return false;
    }

    bool pos_no_conquerida(int i, int j) {
        if (pos_valida(i, j) and cell(i, j).owner == -1) return true;
        return false;
    }

    Dir inversDir(Dir d) {
        if (d == Down) return Up;
        if (d == Up) return Down;
        if (d == Left) return Right;
        if (d == Right) return Left;
        if (d == UL) return DR;
        if (d == DR) return UL;
        if (d == LD) return RU;
        if (d == RU) return LD;
        return (Dir)-1;
    }

    // Si et vols allunyar posa la teva posició a pos b
    Dir decidirDir(Pos a, Pos b) {
        Dir res = (Dir)-1;
        int di = a.i - b.i;
        int dj = a.j - b.j;
        if (di < 0 and dj < 0) {
            if (abs(di) > abs(dj)) res = Down;
            else res = Right;
        }
        else if (di > 0 and dj < 0) {
            if (abs(di) > abs(dj)) res = Up;
            else res = Right;
        }
        else if (di < 0 and dj > 0) {
            if (abs(di) > abs(dj)) res = Down;
            else res = Left;
        }
        else if (di > 0 and dj > 0) {
            if (abs(di) > abs(dj)) res = Up;
            else res = Left;
        }
        return res;
    }

    // Si et vols apropar posa la teva posició a pos a
    // Si et vols allunyar posa la teva posició a pos b
    Dir decidirDirFantasmes(Pos a, Pos b) {
        Dir res = (Dir)-1;
        int di = a.i - b.i;
        int dj = a.j - b.j;
        if (di < 0 and dj < 0 and pos_buida(a + DR)) res = DR;
        else if (di > 0 and dj < 0 and pos_buida(a + LD)) res = LD;
        else if (di < 0 and dj > 0 and pos_buida(a + RU)) res = RU;
        else if (di > 0 and dj > 0 and pos_buida(a + UL)) res = UL;
        else if (dj < 0 and pos_buida(a + Right)) res = Right;
        else if (dj > 0 and pos_buida(a + Left)) res = Left;
        else if (di < 0 and pos_buida(a + Down)) res = Down;
        else if (di > 0 and pos_buida(a + Up)) res = Up;
        return res;
    }

    // Fem la cerca inversa per trobar la direccio inversa que hem de prendre
    Dir aproparse(Pos p, Pos a) {
        // Com la funcio es poc eficient, si tenim poc temps de CPU, utilitzem decidirDir
        if (status(me()) >= 0.9) return decidirDir(p, a);
        vector<vector<bool>> vist(60, vector<bool>(60, false));
        queue<pair<Pos, Dir>> q;
        q.push({a, (Dir)-1});
        vist[p.i][p.j] = true;

        while (not q.empty()) {
            Pos np = q.front().first;
            Dir d = q.front().second;
            q.pop();

            vector<Pos> adj = {np + DR, np + UL, np + LD, np + RU, np + Down, np + Up, np + Right, np + Left};
            for (int i = 0; i < (int)dirs.size(); ++i) {
                Pos adj_p = np + dirs[i];
                if (adj_p == p) return inversDir(dirs[i]);
                if (pos_valida(adj_p) and not vist[adj_p.i][adj_p.j]) {
                    vist[adj_p.i][adj_p.j] = true;
                    if (d == (Dir)-1) q.push({adj_p, dirs[i]});
                    else q.push({adj_p, d});
                }
            }
        }
        return (Dir)-1;
    }

    // p: posicio actual, a: posicio de la que es vol allunyar
    Dir allunyarse(Pos p, Pos a) {
        int di = a.i - p.i;
        int dj = a.j - p.j;
        // Maximitzem la distancia en una unica direccio ja que voldemort pot anar en diagonal
        if (abs(di) > abs(dj)) {
            if (di < 0 and pos_buida(p + Down)) return Down;
            if (di > 0 and pos_buida(p + Up)) return Up;
            if (dj < 0 and pos_buida(p + Right)) return Right;
            if (dj > 0 and pos_buida(p + Left)) return Left;
        } 
        else {
            if (dj < 0 and pos_buida(p + Right)) return Right;
            if (dj > 0 and pos_buida(p + Left)) return Left;
            if (di < 0 and pos_buida(p + Down)) return Down;
            if (di > 0 and pos_buida(p + Up)) return Up;
        }

        if (di == 0)  {
            if (pos_buida(p + Up)) return Up;
            if (pos_buida(p + Down)) return Down;
        }
        if (dj == 0) {
            if (pos_buida(p + Left)) return Left;
            if (pos_buida(p + Right)) return Right;
        }
        return (Dir)-1;
    }
    
    // Busca el llibre mes proper
    void llibre(Pos p, Pos& res, int min_dist) {
        vector<vector<bool>> vist(60, vector<bool>(60, false));
        queue<pair<Pos, int>> q;
        q.push({p, 0});
        vist[p.i][p.j] = true;

        while (not q.empty()) {
            Pos np = q.front().first;
            int dist = q.front().second;
            q.pop();

            if (dist > min_dist) return;
            if (cell(np).book) {
                res = np;
                return;
            }
            vector<Pos> adj = {{np.i + 1, np.j}, {np.i - 1, np.j}, {np.i, np.j + 1}, {np.i, np.j - 1}};
            for (int i = 0; i < (int)adj.size(); ++i) {
                Pos adj_p = adj[i];
                if (pos_buida(adj_p) and not vist[adj_p.i][adj_p.j]) {
                    vist[adj_p.i][adj_p.j] = true;
                    q.push({adj_p, dist + 1});
                }
            }
        }
    }

    // Busca el llibre mes proper a la unitat y torna la direcció que hauria de prendre
    Dir buscarLlibre(Pos p, int min_dist) {
        Pos res = {-1, -1};
        llibre(p, res, min_dist);
        if (unit(cell(p).id).type == Wizard) return aproparse(p, res);
        return decidirDirFantasmes(p, res);
    }

    vector<int> makeSpell(const vector<int>& ingr) {
        int n = ingr.size();
        vector<int> res(n, -1);
        int sum = 0;
        for (int i = 0; i < n; ++i) sum += ingr[i];
        
        sum /= n/3;   // Grups de 3 ingredients

        int grup = 0;
        for (int i = 0; i < n - 2; ++i) {
            for (int j = i + 1; j < n - 1 and res[i] == -1; ++j) {
                for (int k = j + 1; k < n and res[j] == -1; ++k) {
                    if (ingr[i] + ingr[j] + ingr[k] == sum and res[k] == -1) {
                        res[i] = res[j] = res[k] = grup++;
                    }
                }
            }
        }
        return res;
    }


    // Invaeix les posicions collindants sense pintar per la nostra casa, prioritja les ja pintades per altres cases
    Dir invairEspai(Pos p) {
        for (int j = 0; j < (int)dirs.size(); ++j) {
            Dir d = dirs[j];
            Pos np = p + d;
            if (pos_no_conquerida(np)) {
                if (unit(cell(p).id).type == Wizard) return aproparse(p, np);
                return decidirDirFantasmes(p, np);
            }
        }
        return (Dir)-1;
    }

    // Retorna les ids del personatge més proper a voldemort
    vector<int> mesProperVold() {
        vector<vector<bool>> vist(60, vector<bool>(60, false));
        queue<pair<Pos, int>> q;
        vector<int> res;
        Pos p = pos_voldemort();
        q.push({p, 0});
        vist[p.i][p.j] = true;
        int dist = 60;

        while (not q.empty()) {
            Pos np = q.front().first;
            int d = q.front().second;
            q.pop();

            int id = cell(np).id;
            if (id != -1) {
                if (d < dist) {
                    dist = d;
                    res.clear();
                    res.push_back(id);
                } 
                else if (d == dist) res.push_back(id);
            }
            if (res.empty()) {
                vector<Pos> adj = {np + DR, np + UL, np + LD, np + RU, np + Down, np + Up, np + Right, np + Left};
                for (int i = 0; i < (int)adj.size(); ++i) {
                    Pos adj_p = adj[i];
                    if (pos_valida(adj_p) and not vist[adj_p.i][adj_p.j]) {
                        vist[adj_p.i][adj_p.j] = true;
                        q.push({adj_p, d + 1});
                    }
                }
            }
        }
        return res;
    }

/*
    Dir atacar() {
        return Down;
    }
*/
    virtual void play() {
        const int MIN_DIST_LLIBRE = 60;
        //vector<int> ws = wizards(me());
        //for (int i = 0; i < (int)ws.size(); ++i) move(ws[i], aproparse(unit(ws[i]).pos, Pos(0,0)));
        
        vector<int> aprop = mesProperVold();
        for (int i = 0; i < (int)aprop.size(); ++i) move(aprop[i], allunyarse(unit(aprop[i]).pos, pos_voldemort()));

        vector<int> ingredients = spell_ingredients();
        vector<int> ws = wizards(me());

        for (int i = 0; i < (int)ws.size(); ++i) {
            Dir d = buscarLlibre(unit(ws[i]).pos, MIN_DIST_LLIBRE);
            //if (d == (Dir)-1) d = atacar();
            if (d == (Dir)-1) d = invairEspai(unit(ws[i]).pos);
            if (d != (Dir)-1) move(ws[i], d);
        }
        
        int g = ghost(me());
        if (unit(g).resting_rounds() == 0) spell(g, makeSpell(ingredients));
        move(g, buscarLlibre(unit(g).pos, MIN_DIST_LLIBRE));
        move(g, invairEspai(unit(g).pos));

    }
};

/**
 * Do not modify the following line.
 */
RegisterPlayer(PLAYER_NAME);
