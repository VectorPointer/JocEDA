#include "Player.hh"

/**
 * Write the name of your player and save this file
 * with the same name and .cc extension.
 */
#define PLAYER_NAME BigTortilla5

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
    
    int punts_conquerir = points_per_owned_cell();
    int punts_atacar = points_for_converting_wizard();
    int força_llibre = book_magic_strength();

    struct Info {
        Pos pos;
        Dir dir;
        int dist;
        int punts;
    };
    struct Cmp {
        bool operator()(const Info& a, const Info& b) const {
            if (a.dist != b.dist) return a.dist > b.dist; // distancies petites
            return a.punts < b.punts; // altes puntuacions
        }
    };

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

    bool pos_ocupada_mag_aliat(Pos p) {
        if (pos_ocupada_aliat(p) and unit(cell(p).id).type == Wizard) return true;
        return false;
    }

    bool pos_ocupada_mag_aliat(int i, int j) {
        if (pos_ocupada_aliat(i, j) and unit(cell(i, j).id).type == Wizard) return true;
        return false;
    }

    bool pos_ocupada_enemic(Pos p) {
        if (pos_ocupada(p) and cell(p).owner != me()) return true;
        return false;
    }

    bool pos_ocupada_enemic(int i, int j) {
        if (pos_ocupada(i, j) and cell(i, j).owner != me()) return true;
        return false;
    }

    bool pos_ocupada_mag_enemic(Pos p) {
        if (pos_ocupada_enemic(p) and unit(cell(p).id).type == Wizard) return true;
        return false;
    }

    bool pos_ocupada_mac_enemic(int i, int j) {
        if (pos_ocupada_enemic(i, j) and unit(cell(i, j).id).type == Wizard) return true;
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

    bool pos_adjacent_voldemort(Pos p) {
        Pos vold = pos_voldemort();
        if (p == vold) return true;
        for (int i = 0; i < (int)dirsFantasmes.size(); ++i) {
            if (p + dirsFantasmes[i] == vold) return true;
        }
        return false;
    }

    // Ens torna la direccio a la que tenim un enemic adjacent si no te el doble de força que nosaltres
    Dir pos_adjacent_enemic(Pos p) {
        for (int i = 0; i < (int)dirs.size(); ++i) {
            Pos p_adj = p + dirs[i];
            if (pos_ocupada_enemic(p_adj)){
                int f = magic_strength(me());
                int f2 = magic_strength(cell(p_adj).owner);
                if (2*f > f2) return dirs[i];
            } 
        }
        return (Dir)-1;
    }

    int puntsPos(Pos p) {
        Cell c = cell(p);
        // Donem punts a obtenir llibres per poder obtenir mes força-> obtenir mes punts en batalles
        if (c.book) return força_llibre;
        if (pos_ocupada_enemic(p)) {
            if (unit(cell(p).id).type == Ghost) return (rounds_spell_resting_ghost() - unit(cell(p).id).resting_rounds())/20;
            int f = magic_strength(me());
            int f2 = magic_strength(c.owner);
            if (f > 2*f2) return punts_atacar;
            if (2*f < f2) return -punts_atacar;
            return punts_atacar*(0.3+0.7*(f/(f+f2)));
        }
        if (pos_ocupada_aliat(p)) return -20;
        if (pos_conquerida(p)) return 2* punts_conquerir;
        if (pos_no_conquerida(p)) return punts_conquerir;
        if (pos_adjacent_voldemort(p)) return -999;
        return 0;
    }

    Dir moviment_restant(Pos p) {
        const vector<Dir>* v;
        if (unit(cell(p).id).type == Ghost) v = &dirsFantasmes;
        else v = &dirs;
        for (int i = 0; i < (int)v->size(); ++i) {
            Pos adj = p + (*v)[i];
            if (not pos_ocupada_aliat(adj) and pos_valida(adj)) return (*v)[i];
        }
        return (Dir)-1;
    }

    template <typename Func>
    Dir buscar(Pos p, Func desti, int min_dist) {
        struct Info {
            Pos pos;
            Dir dir;
            int dist;
            int punts;
        };
        auto cmp = [](const Info& a, const Info& b) {
            if (a.dist != b.dist) return a.dist > b.dist; // distancies petites
            return a.punts < b.punts; // altes puntuacions
        };
        priority_queue<Info, vector<Info>, decltype(cmp)> q(cmp);

        vector<vector<bool>> vist(60, vector<bool>(60, false));
        vist[p.i][p.j] = true;

        const vector<Dir>* v;
        if (unit(cell(p).id).type == Ghost) v = &dirsFantasmes;
        else v = &dirs;

        for (int i = 0; i < (int)v->size(); ++i) {
            Dir d = (*v)[i];
            Pos adj = p + d;
            if (pos_buida(adj) or (pos_valida(adj) and unit(cell(p).id).type != Ghost)) {
                q.push({adj, d, 0, 0});
                vist[adj.i][adj.j] = true;
                if (desti(adj)) return d;
            }
        }

        while (not q.empty()) {
            Pos pos = q.top().pos;
            Dir dir = q.top().dir;
            int dist = q.top().dist;
            int punts = q.top().punts;
            q.pop();

            if (dist > min_dist) return (Dir)-1;
            for (int i = 0; i < (int)v->size(); ++i) {
                Pos np = pos + (*v)[i];
                if (pos_valida(np) and not vist[np.i][np.j]) {
                    if (desti(np)) return dir;
                    vist[np.i][np.j] = true;
                    punts += puntsPos(np);
                    q.push({np, dir, dist + 1, punts});
                }
            }
            
        }
        return (Dir)-1;
    }

    Dir aproparse(Pos p, Pos a) {
        Dir d = buscar(p, [&](Pos p_adj) {return p_adj == a;}, 60);
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
    }

    Dir buscarLlibre(Pos p, int min_dist = 60) {
        Dir d = buscar(p, [&](Pos p_adj) {return cell(p_adj).book;}, min_dist);
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
    }

    Dir buscarEnemic(Pos p, int min_dist = 60, double fenem = 1) {
        return buscar(p, [&](Pos p_adj) {return pos_ocupada_mag_enemic(p_adj) and unit(cell(p_adj).id).type != Ghost and 
        (magic_strength(cell(p_adj).owner)*fenem < magic_strength(me()));}, min_dist);
    }


    // Invaeix les posicions collindants sense pintar per la nostra casa, prioritja les ja pintades per altres cases
    Dir invairEspai(Pos p, int min_dist = 60) {
        Dir d = buscar(p, [&](Pos p_adj) {return pos_no_conquerida(p_adj) or pos_conquerida(p_adj);}, min_dist);
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
    }

    // Busca el mag mes proper a un llibre, retorna la direccio del cami mes curt y m es la posicio del mag
    // Si troba un enemic més aprop del llibre, retorna -1
    Info buscarMag(Pos p) {
        Cmp cmp;
        priority_queue<Info, vector<Info>, decltype(cmp)> q(cmp);
        q.push({p, (Dir)-1, 0, 0});

        vector<vector<bool>> vist(60, vector<bool>(60, false));
        vist[p.i][p.j] = true;
        int min_dist = 60;
        Info res = {p, (Dir)-1, 0, 0};
        while (not q.empty()) {
            Pos pos = q.top().pos;
            int dist = q.top().dist;
            int punts = q.top().punts;
            q.pop();

            if (dist > min_dist) return res;
            for (int i = 0; i < (int)dirs.size(); ++i) {
                Pos np = pos + dirs[i];
                if (pos_ocupada(np) and not vist[np.i][np.j]) {
                    min_dist = dist; // min_dist sempre es <= dist
                    if (pos_ocupada_mag_aliat(np)) res = {np, inversDir(dirs[i]), dist + 1, punts + puntsPos(np)};
                }
                else if (pos_valida(np) and not vist[np.i][np.j]) {
                    vist[np.i][np.j] = true;
                    q.push({np, inversDir(dirs[i]), dist + 1, punts + puntsPos(np)});
                }
            }
        }
        return res;
    }

    // p: posicio actual, a: posicio de la que es vol allunyar
    Dir allunyarse(Pos p, Pos a) {
        int di = a.i - p.i;
        int dj = a.j - p.j;
        Dir d = buscarLlibre(p, max(abs(di), abs(dj)));
        if (d != (Dir)-1) return d;
        d = buscarEnemic(p, max(abs(di), abs(dj)) - 1, 0);
        if (d != (Dir)-1) return d;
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
            Pos pos = q.front().first;
            int d = q.front().second;
            q.pop();

            int id = cell(pos).id;
            if (id != -1) {
                if (d < dist) {
                    dist = d;
                    res.clear();
                    res.push_back(id);
                } 
                else if (d == dist or d == dist + 1) res.push_back(id);
            }
            if (res.empty()) {
                for (int i = 0; i < (int)dirsFantasmes.size(); ++i) {
                    Pos adj_p = pos + dirsFantasmes[i];
                    if (pos_ok(adj_p) and not vist[adj_p.i][adj_p.j]) {
                        vist[adj_p.i][adj_p.j] = true;
                        q.push({adj_p, d + 1});
                    }
                }
            }
        }
        return res;
    }

    vector<Pos> cercaLlibres() {
        vector<Pos> res;
        for (int i = 0; i < 60; ++i) {
            for (int j = 0; j < 60; ++j) {
                if (cell(i, j).book) res.push_back(Pos(i, j));
            }
        }
        return res;
    }

    virtual void play() {
        // Ens allunyem de voldemort
        vector<int> aprop = mesProperVold();
        for (int i = 0; i < (int)aprop.size(); ++i) move(aprop[i], allunyarse(unit(aprop[i]).pos, pos_voldemort()));
        //for (int i = 0; i < (int)aprop.size(); ++i) cerr << unit(aprop[i]).pos << ' ';


        // Si puede, el fantasma usa el hechizo
        vector<int> ingredients = spell_ingredients();
        int g = ghost(me());
        if (unit(g).resting_rounds() == 0 and round() < num_rounds() - 50 and 
        round() > rounds_spell_resting_ghost()) spell(g, makeSpell(ingredients));
        Dir dg = buscarLlibre(unit(g).pos);
        if (dg == (Dir)-1) dg = invairEspai(unit(g).pos);
        if (dg != (Dir)-1) move(g, dg);

        vector<int> ws = wizards(me());
        for (int i = 0; i < (int)ws.size(); ++i) {
            // Si tenim un enemic al costat, ataquem (excepte que ens dobli la força)
            Dir d = pos_adjacent_enemic(unit(ws[i]).pos);
            if (d != (Dir)-1) move(ws[i], d);
        }

        // Enviem al mag mes proper a per els llibres
        vector<Pos> llibres = cercaLlibres();
        Cmp cmp;
        priority_queue<Info, vector<Info>, decltype(cmp)> prioritats(cmp); // Prioritzem els llibres que estan més aprop 
        for (int i = 0; i < (int)llibres.size(); ++i) {
            Info inf = buscarMag(llibres[i]);
            if (inf.dir != (Dir)-1 and inf.pos != Pos(-1,-1)) prioritats.push(inf);
        }
        for (int i = 0; i < (int)prioritats.size(); ++i) {
            Info inf = prioritats.top();
            move(cell(inf.pos).id, inf.dir);
            prioritats.pop();
        }
        
        // Si no tenim cap enemic al costat ni som els mes propers a un llibre
        for (int i = 0; i < (int)ws.size(); ++i) {
            Pos p = unit(ws[i]).pos;
            Dir d = buscarEnemic(p, 3, 2);
            if (d == (Dir)-1) d = buscarLlibre(p);
            if (d == (Dir)-1) d = invairEspai(p);
            if (d == (Dir)-1) d = moviment_restant(p);
            if (d != (Dir)-1) move(ws[i], d);
        }

    }
};

/**
 * Do not modify the following line.
 */
RegisterPlayer(PLAYER_NAME);