#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <math.h>

using namespace std;

const int MAX_POINTS = 50;

struct point
{
    double x;
    double y;
    double z;
    point(double a, double b, double c) : x(a), y(b), z(c) {}
};

void lectura(string archivo, vector<point> &points)
{
    ifstream file(archivo);
    double x, y, z;
    while (file >> x >> y >> z)
    {
        // cout << "punto Leido: " << x << " " << y << " " << z << endl;
        points.push_back(point(x, y, z));
    }
}

struct nodo
{
    vector<point> points;
    nodo *hijos[8];
    point bottomleft;
    double h;
    nodo(point bl, double size) : bottomleft(bl), h(size)
    {
        for (int i = 0; i < 8; i++)
            hijos[i] = nullptr;
    }
};

void buscar_raiz(vector<point> points, double &h, point &bottomleft)
{
    double xmin = points[0].x, xmax = points[0].x;
    double ymin = points[0].y, ymax = points[0].y;
    double zmin = points[0].z, zmax = points[0].z;
    for (auto a : points)
    {
        xmin = min(xmin, a.x);
        ymin = min(ymin, a.y);
        zmin = min(zmin, a.z);
        xmax = max(xmax, a.x);
        ymax = max(ymax, a.y);
        zmax = max(zmax, a.z);
    }
    h = max(max(xmax - xmin, ymax - ymin), zmax - zmin);
    bottomleft.x = xmin;
    bottomleft.y = ymin;
    bottomleft.z = zmin;
}

class Octree
{
private:
    int npoints;
    nodo *root;
    int octante(nodo *, const point &);
    nodo *crearOctante(nodo *, int);
    void insert2(nodo *, const point &);
    bool exist2(nodo *, const point &);
    void print_Octree2(nodo *, int);
    void find_closest2(nodo *, const point &, double &, point &);
    void convertir_obj2(nodo* , ofstream& , int& );

public:
    Octree(point bl, double h);
    bool exist(const point &);
    void insert(const point &);
    point find_closest(const point &, int radius);
    void get_informacion();
    void print_Octree();
    void convertir_obj(const string& );

};

int main()
{
    vector<point> points;
    point bl(0, 0, 0);
    double h;

    lectura("aguila.xyz", points);
    buscar_raiz(points, h, bl);

    Octree octree(bl, h);

    cout << "\nComenzando a insertar puntos... \n";
    for (auto p : points)
    {
        octree.insert(p);
    }
    cout << "Fin de la insercion\n";

    octree.get_informacion();

    cout << "\nPrueba del la funcion exist(): \n";
    if (octree.exist(point(-5.664319, -0.213825, -2.962908)))
        cout << "Si Existe el punto: (-5.664319, -0.213825, -2.962908)\n";
    else
        cout << "No existe el punto\n";
    if (octree.exist(point(-5.114319, -0.213825, -2.962908)))
        cout << "Si Existe el punto: (-5.114319, -0.213825, -2.962908)\n";
    else
        cout << "No existe el punto\n";

    point c = octree.find_closest(point(-5.664319, -0.213825, -2.962908), 5);

    cout << "El punto más cercano es: (" << c.x << ", " << c.y << ", " << c.z << " )\n";

    cout << "Imprimiendo arbol: \n";
    // octree.print_Octree();

    octree.convertir_obj("puntos.obj");
    cout << "puntos guardados en un archivo .obj\n";
    return 0;
}

Octree::Octree(point bl, double h)
{
    root = new nodo(bl, h);
    npoints = 0;
}

int Octree::octante(nodo *n, const point &p)
{
    double midx = n->bottomleft.x + n->h / 2;
    double midy = n->bottomleft.y + n->h / 2;
    double midz = n->bottomleft.z + n->h / 2;
    int oct = 0;
    if (p.x >= midx)
        oct += 1;
    if (p.y >= midy)
        oct += 2;
    if (p.z >= midz)
        oct += 4;
    return oct;
}

nodo *Octree::crearOctante(nodo *n, int oct)
{
    double nh = n->h / 2;
    bool bx = (oct) % 2;
    bool by = (oct / 2) % 2;
    bool bz = (oct / 4) % 2;
    double x = n->bottomleft.x;
    double y = n->bottomleft.y;
    double z = n->bottomleft.z;
    if (bx)
        x += nh;
    if (by)
        y += nh;
    if (bz)
        z += nh;
    return new nodo(point(x, y, z), nh);
}

void Octree::insert(const point &p)
{
    npoints++;
    insert2(root, p);
}

void Octree::insert2(nodo *n, const point &p)
{
    if (n->points.size() < MAX_POINTS && n->hijos[0] == nullptr)
    {
        n->points.push_back(p);
        // cout << "Insertando punto en hoja: (" << p.x << ", " << p.y << ", " << p.z << ")" << endl;
        return;
    }
    if (n->hijos[0] == nullptr)
    {
        vector<point> temp = n->points;
        temp.push_back(p);
        n->points.clear();
        for (auto &pt : temp)
        {
            int oct = octante(n, pt);
            if (n->hijos[oct] == nullptr)
                n->hijos[oct] = crearOctante(n, oct);
            insert2(n->hijos[oct], pt);
        }
    }
    else
    {
        int oct = octante(n, p);
        if (n->hijos[oct] == nullptr)
            n->hijos[oct] = crearOctante(n, oct);
        insert2(n->hijos[oct], p);
    }
}

void Octree::get_informacion()
{
    cout << "Tamano de la raiz: " << root->h << endl;
    cout << "Bottom left de la raiz: ( x: " << root->bottomleft.x << ", y: " << root->bottomleft.y << ", z: " << root->bottomleft.z << " )" << endl;
    cout << "Total de puntos: " << npoints << endl;
}

bool Octree::exist(const point &p)
{
    return exist2(root, p);
}

bool Octree::exist2(nodo *n, const point &p)
{
    if (!n)
        return false;
    for (auto a : n->points)
        if (a.x == p.x && a.y == p.y && a.z == p.z)
            return true;
    for (int i = 0; i < 8; i++)
        if (exist2(n->hijos[i], p))
            return true;
    return false;
}

void Octree::print_Octree2(nodo *n, int nivel)
{
    if (!n)
        return;

    for (int i = 0; i < nivel; i++)
        cout << "  ";
    for (auto a : n->points)
        cout << "(" << a.x << "," << a.y << "," << a.z << ") ";
    cout << endl;

    for (int i = 0; i < 8; i++)
        print_Octree2(n->hijos[i], nivel + 1);
}

void Octree::print_Octree()
{
    print_Octree2(root, 0);
}

double distancia(const point &a, const point &b)
{
    return sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

void Octree::find_closest2(nodo *n, const point &pt, double &bd, point &best)
{
    if (!n)
        return;

    for (const auto &p : n->points)
    {
        if (!(p.x == pt.x && p.y == pt.y && p.z == pt.z))
        {
            double d = distancia(p, pt);
            if (d < bd)
            {
                bd = d;
                best = p;
            }
        }
    }

    for (int i = 0; i < 8; i++)
    {
        if (n->hijos[i])
            find_closest2(n->hijos[i], pt, bd, best);
    }
}

point Octree::find_closest(const point &pt, int radius)
{
    point best = pt;
    double bd = radius;

    find_closest2(root, pt, bd, best);

    return best;
}

void Octree::convertir_obj(const string& filename) 
{
    ofstream file(filename);
    int vertices = 1; 
    convertir_obj2(root, file, vertices);
    file.close();
}

void Octree::convertir_obj2(nodo* n, ofstream& file, int& vertices) 
{
    if (!n) {
        return;
    }

    bool hoja = true;
    for (int i = 0; i < 8; i++) {
        if (n->hijos[i] != nullptr) {
            hoja = false;
            break;
        }
    }

    if (hoja) {
        double x = n->bottomleft.x;
        double y = n->bottomleft.y;
        double z = n->bottomleft.z;
        double h = n->h;

        file << "v " << x << " " << y << " " << z << endl;
        file << "v " << x + h << " " << y << " " << z << endl;
        file << "v " << x + h << " " << y + h << " " << z << endl;
        file << "v " << x << " " << y + h << " " << z << endl;
        file << "v " << x << " " << y << " " << z + h << endl;
        file << "v " << x + h << " " << y << " " << z + h << endl;
        file << "v " << x + h << " " << y + h << " " << z + h << endl;
        file << "v " << x << " " << y + h << " " << z + h << endl;
        
        file << "f " << vertices << " " << vertices + 1 << " " << vertices + 2 << " " << vertices + 3 << endl;
        file << "f " << vertices + 4 << " " << vertices + 7 << " " << vertices + 6 << " " << vertices + 5 << endl;
        file << "f " << vertices + 3 << " " << vertices + 2 << " " << vertices + 6 << " " << vertices + 7 << endl;
        file << "f " << vertices << " " << vertices + 4 << " " << vertices + 5 << " " << vertices + 1 << endl;
        file << "f " << vertices << " " << vertices + 3 << " " << vertices + 7 << " " << vertices + 4 << endl;
        file << "f " << vertices + 1 << " " << vertices + 5 << " " << vertices + 6 << " " << vertices + 2 << endl;
        
        vertices += 8;
    } else {
        for (int i = 0; i < 8; i++) {
            convertir_obj2(n->hijos[i], file, vertices);
        }
    }
}