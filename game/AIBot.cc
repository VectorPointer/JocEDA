#include "Player.hh"

/**
 * Write the name of your player and save this file
 * with the same name and .cc extension.
 */
#define PLAYER_NAME BigTortilla6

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
    map<Pos, int> dist_llibre;
    
    int punts_conquerir = points_per_owned_cell();
    int punts_atacar = points_for_converting_wizard();
    int força_llibre = book_magic_strength();

    // Pos, Dir, Dist, Punts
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

    bool pos_buida(Pos p) {
        if (pos_valida(p) and cell(p).id == -1) return true;
        return false;
    }

    bool pos_ocupada(Pos p) {
        if (pos_valida(p) and cell(p).id != -1) return true;
        return false;
    }

    bool pos_ocupada_aliat(Pos p) {
        if (pos_ocupada(p) and cell(p).owner == me()) return true;
        return false;
    }

    bool pos_ocupada_mag_aliat(Pos p) {
        if (pos_ocupada_aliat(p) and unit(cell(p).id).type == Wizard) return true;
        return false;
    }

    bool pos_ocupada_enemic(Pos p) {
        if (pos_ocupada(p) and cell(p).owner != me()) return true;
        return false;
    }

    bool pos_ocupada_mag_enemic(Pos p) {
        if (pos_ocupada_enemic(p) and unit(cell(p).id).type == Wizard) return true;
        return false;
    }

    bool pos_conquerida(Pos p) {
        if (pos_valida(p) and cell(p).owner != me()) return true;
        return false;
    }

    bool pos_no_conquerida(Pos p) {
        if (pos_valida(p) and cell(p).owner == -1) return true;
        return false;
    }

    Dir inversDir(Dir d) {
        switch (d) {
            case Up: return Down;
            case Down: return Up;
            case Left: return Right;
            case Right: return Left;
            case UL: return DR;
            case DR: return UL;
            case LD: return RU;
            case RU: return LD;
            default: return (Dir)-1;
        }
    }

    // Ens torna la direccio a la que tenim un enemic adjacent si no te el doble de força que nosaltres
    Dir pos_adjacent_enemic(Pos p) {
        for (int i = 0; i < (int)dirs.size(); ++i) {
            Dir d = dirs[i];
            Pos p_adj = p + d;
            if (pos_ocupada_enemic(p_adj)){
                int f = magic_strength(me());
                int f2 = magic_strength(cell(p_adj).owner);
                if (f2 > 2*f) return inversDir(d);
                return d;
            } 
        }
        return (Dir)-1;
    }

    int pos_propera_voldemort(Pos p) {
        int res = -60;
        int dist = calcular_distancia(p, pos_voldemort());
        if (dist == 0) return -999; 
        return res/dist;
    }

    // Posicio a la que anem y posicio de la que venim
    int puntsPos(Pos a, Pos p) {
        Cell c = cell(a);
        int punts = pos_propera_voldemort(a);
        // Donem punts a obtenir llibres per poder obtenir mes força-> obtenir mes punts en batalles
        if (c.book) return força_llibre + punts;
        if (pos_ocupada_enemic(a)) {
            if (unit(cell(p).id).type == Wizard) {
                if (unit(cell(a).id).type == Ghost) return (rounds_spell_resting_ghost() - unit(cell(a).id).resting_rounds())/20 + punts;
                int f = magic_strength(me());
                int f2 = magic_strength(c.owner);
                if (f > 2*f2) return punts_atacar + punts;
                if (2*f < f2) return -punts_atacar + punts;
                return punts_atacar*(0.3+0.7*(f/(f+f2))) + punts;
            }
            else return -(rounds_spell_resting_ghost() - unit(cell(p).id).resting_rounds()) + punts;
            
        }
        if (pos_ocupada_aliat(a))  {
            if (unit(cell(a).id).is_in_conversion_process()) return punts_atacar + punts;
            return -20 + punts;
        }
        if (pos_conquerida(a)) return 2* punts_conquerir + punts;
        if (pos_no_conquerida(a)) return punts_conquerir + punts;
        return punts;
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
    // p: posicio inicial, desti: condicio de la casella que busquem, min_dist: distancia minima a la que s'ha de complir la condicio
    // Info: pos: posicio final, dir: direccio inicial, dist: distancia, punts
    Info buscar(Pos p, Func desti, int min_dist) {
        Cmp cmp;
        priority_queue<Info, vector<Info>, decltype(cmp)> q(cmp);

        vector<vector<bool>> vist(60, vector<bool>(60, false));
        vist[p.i][p.j] = true;

        const vector<Dir>* v;
        if (unit(cell(p).id).type == Ghost) v = &dirsFantasmes;
        else v = &dirs;

        for (int i = 0; i < (int)v->size(); ++i) {
            Dir d = (*v)[i];
            Pos adj = p + d;
            if (pos_buida(adj) or (pos_ocupada_mag_enemic(adj) and unit(cell(p).id).type != Ghost)) {
                Info inf = {adj, d, 1, puntsPos(adj, p)};
                q.push(inf);
                vist[adj.i][adj.j] = true;
                if (desti(adj)) return inf;
            }
        }

        while (not q.empty()) {
            Pos pos = q.top().pos;
            Dir dir = q.top().dir;
            int dist = q.top().dist;
            int punts = q.top().punts;
            q.pop();

            if (dist > min_dist) return {Pos(-1, -1), (Dir)-1, 0, 0};
            for (int i = 0; i < (int)v->size(); ++i) {
                Pos np = pos + (*v)[i];
                if ((pos_buida(np) or (pos_valida(np) and unit(cell(p).id).type != Ghost)) and not vist[np.i][np.j]) {
                    Info inf = {np, dir, dist + 1, punts + puntsPos(np, p)/(dist + 1)};
                    if (desti(np)) return inf;
                    vist[np.i][np.j] = true;
                    q.push(inf);
                }
            }
            
        }
        return {Pos(-1, -1), (Dir)-1, 0, 0};
    }

    Dir aproparse(Pos p, Pos a) {
        Dir d = buscar(p, [&](Pos p_adj) {return p_adj == a;}, 60).dir;
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
    }

    Dir buscarLlibre(Pos p, int min_dist = 60) {
        Dir d = buscar(p, [&](Pos p_adj) {return cell(p_adj).book;}, min_dist).dir;
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
    }

    Dir buscarEnemic(Pos p, int min_dist = 60, double fenem = 1) {
        return buscar(p, [&](Pos p_adj) {return pos_ocupada_mag_enemic(p_adj) and unit(cell(p_adj).id).type != Ghost and 
        (magic_strength(cell(p_adj).owner)*fenem < magic_strength(me()));}, min_dist).dir;
    }

    // Si li treu el llibre a un altre mag, la posicio del mag al que se li treu el llibre es retorna a p
    // llibres: mapa de llibres sent buscats, p: mag buscant llibre
    void buscarMesProperLlibre(map<Pos, Info>& llibres, Pos& p_mag, int min_dist = 60) {
        Info info = buscar(p_mag, [&](Pos p_adj) {return cell(p_adj).book;}, min_dist);
        Pos p_llibre = info.pos;
        info.pos = p_mag;
        map<Pos, Info>::iterator it = llibres.find(p_llibre);    // Busquem la posicio del llibre en el map
        if (it == llibres.end()) llibres[p_llibre] = info;
        else if (info.dist < it->second.dist) {      // Si la distancia nova es mes petita que la vella, ens quedem amb la nova
            p_mag = it->second.pos;     // Guardem la posicio del mag antic en p_mag
            it->second = info;
            return;
        }
        p_mag = Pos(-1, -1);
    }

    // Invaeix les posicions collindants sense pintar per la nostra casa, prioritja les ja pintades per altres cases
    Dir invairEspai(Pos p, int min_dist = 60) {
        Dir d = buscar(p, [&](Pos p_adj) {return pos_no_conquerida(p_adj) or pos_conquerida(p_adj);}, min_dist).dir;
        if (pos_buida(p + d)) return d;
        return (Dir)-1;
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

    int calcular_distancia(Pos p, Pos a) {
        return abs(p.i - a.i) + abs(p.j - a.j); 
    }

    virtual void play() {
        // Ens allunyem de voldemort
        vector<int> aprop = mesProperVold();
        for (int i = 0; i < (int)aprop.size(); ++i) move(aprop[i], allunyarse(unit(aprop[i]).pos, pos_voldemort()));

        // Si puede, el fantasma usa el hechizo
        vector<int> ingredients = spell_ingredients();
        int g = ghost(me());
        if (unit(g).resting_rounds() == 0 and round() < num_rounds() - 50 and 
        round() > rounds_spell_resting_ghost()) spell(g, makeSpell(ingredients));
        Dir dg = buscarLlibre(unit(g).pos);
        if (dg == (Dir)-1) dg = invairEspai(unit(g).pos);
        if (dg != (Dir)-1) move(g, dg);

        vector<int> ws = wizards(me());
        // Si tenim un enemic al costat, ataquem (excepte que ens dobli la força)
        for (int i = 0; i < (int)ws.size(); ++i) {
            Dir d = pos_adjacent_enemic(unit(ws[i]).pos);
            if (d != (Dir)-1) move(ws[i], d);
        }
        // Mapa dels llibres que estan sent buscats
        // first: posicio del llibre, second: pos: posicio del mag, dir: direccio inicial, dist: distancia, punts
        map<Pos, Info> llibres;
        // Set dels mags que necesiten llibre
        set<Pos> mags;
        for (int i = 0; i < (int)ws.size(); ++i) mags.insert(unit(ws[i]).pos);
        while (not mags.empty() and (int)llibres.size() <= num_ini_books()) {
            Pos p = *mags.begin();
            buscarMesProperLlibre(llibres, p);
            if (p != Pos(-1, -1)) mags.insert(p);
            mags.erase(mags.begin());
        }
        for (map<Pos, Info>::iterator it = llibres.begin(); it != llibres.end(); ++it) move(cell(it->second.pos).id, it->second.dir);
        // Moviments restants
        for (int i = 0; i < (int)ws.size(); ++i) {
            Pos p = unit(ws[i]).pos;
            if (llibres.find(p) == llibres.end()) {
                Dir d = buscarEnemic(p);
                if (d == (Dir)-1) invairEspai(p);
                if (d == (Dir)-1) buscarLlibre(p);
                if (d != (Dir)-1) move(ws[i], d);
            }
        }
    }
};

/**
 * Do not modify the following line.
 */
RegisterPlayer(PLAYER_NAME);