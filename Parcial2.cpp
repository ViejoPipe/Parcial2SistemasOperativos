/*
Nota: Como los bloques se ajustan exactamente al tamaño que pide el proceso,
el bloque mas pequeño posible que quepa terminara siendo tambien el primer bloque que quepa por eso, First Fit y Best Fit producen lo mismo.
*/

#include <iostream>
#include <fstream>
#include <vector>
#include <list>
#include <string>
#include <cctype>
#include <climits>

using namespace std;

struct Bloque {
    int inicio;     // Direccion de inicio
    int tam;        // Tamaño del bloque
    bool libre;     // true si esta libre
    string proceso; // Nombre del proceso, si esta ocupado
};

/*
Fusiona bloques libres adyacentes en uno solo
Recorre la lista comparando pares (it, nx). Si ambos son libres, suma tamaños y borra nx.
*/
void combinarLibres(list<Bloque>& memoria){

    if(!memoria.empty() && memoria.size() >= 2){
        list<Bloque>::iterator it = memoria.begin();
        list<Bloque>::iterator nx = it;
        nx++;
    
        while(nx != memoria.end()){
            // Si el bloque actual y el siguiente estan libres, los unimos
            if(it->libre && nx->libre){
                it->tam += nx->tam;
                nx = memoria.erase(nx);
            } 
            else {
                it = nx;
                nx++;
            }
        }
    }
}

/*
Libera el bloque ocupado por 'proceso' (una sola region por proceso).
Marca el bloque como libre, limpia el nombre y luego intenta fusionar huecos adyacentes.
*/
void liberarProceso(list<Bloque>& memoria, string proceso){
    bool flag = false;
    list<Bloque>::iterator it = memoria.begin();

    while(it != memoria.end() && !flag){
        if(!it->libre && it->proceso == proceso){
            it->libre = true;
            it->proceso = "";
            flag = true; 
        }
        it++;
    }
    combinarLibres(memoria);
}

/*
Asigna el proceso dentro del bloque apuntado por 'it'.
Si encaja exacto, solo marca como ocupado.
Si el hueco es mas grande, parte en dos: [ocupado tam] + [resto libre].
Mantiene el orden y las direcciones.
*/
void asignarProceso(list<Bloque>& memoria, list<Bloque>::iterator it, string proceso, int tam){
    // Caso 1: el tamaño del hueco es exactamente lo que necesita el proceso
    if(it->tam == tam) {
        it->libre = false;
        it->proceso = proceso;
    }

    // Caso 2: el hueco es mayor -> partir en ocupado + resto libre
    else{
        Bloque ocupado;
        ocupado.inicio = it->inicio;    // El ocupado empieza donde empezaba el hueco
        ocupado.tam = tam;              // Ocupa exactamente lo pedido
        ocupado.libre = false;
        ocupado.proceso = proceso;
    
        Bloque resto;
        resto.inicio = it->inicio + tam;      // El resto empieza despues del ocupado
        resto.tam = it->tam - tam;            // Tamaño sobrante
        resto.libre = true;                   // El resto queda libre
        resto.proceso = "";
    
        *it = ocupado;                // Reemplazar el hueco por el bloque ocupado
        list<Bloque>::iterator pos = it;
        ++pos;
        memoria.insert(pos, resto);   // Insertar el resto libre a continuacion
    }
}

/*
Elige el bloque donde cabra el proceso segun la politica:
0 = First Fit (primer hueco suficiente),
1 = Best Fit  (hueco libre mas pequeño que alcance),
2 = Worst Fit (hueco libre mas grande disponible).
*/
list<Bloque>::iterator elegirBloque(list<Bloque>& memoria, int politica, int tam){
    list<Bloque>::iterator elegido = memoria.end();

    if(politica == 1){
        int mejor = INT_MAX;
        list<Bloque>::iterator it = memoria.begin();
        while(it != memoria.end()){
            if(it->libre && it->tam >= tam && it->tam < mejor){
                mejor = it->tam;
                elegido = it;
            }
            it++;
        }
    } 
    else if(politica == 2){
        int mayor = -1;
        list<Bloque>::iterator it = memoria.begin();
        while(it != memoria.end()){
            if(it->libre && it->tam >= tam && it->tam > mayor){
                mayor = it->tam;
                elegido = it;
            }
            it++;
        }
    } 
    else {
        list<Bloque>::iterator it = memoria.begin();
        bool flag = false;  // para salir del while
        while(it != memoria.end() && !flag){
            if(it->libre && it->tam >= tam){
                elegido = it;
                flag = true;
            }
            it++;
        }
    }

    return elegido;
}

/*
1) Busca hueco con elegirBloque
2) Si existe, llama a asignarProceso y devuelve 1 (exito)
3) Si no existe, devuelve 0 (falta espacio contiguo)
*/
int asignar(list<Bloque>& memoria, int politica, string proceso, int tam){
    int ans = 0;
    list<Bloque>::iterator it = elegirBloque(memoria, politica, tam);
 
    if(it != memoria.end()){
        asignarProceso(memoria, it, proceso, tam);
        ans = 1;
    } 

    return ans;
}

// Fragmentacion externa: suma de los bloques completamente libres
int fragmentacionExterna(list<Bloque>& memoria){
    int externa = 0;
    list<Bloque>::iterator it = memoria.begin();

    while(it != memoria.end()){
        if(it->libre) externa += it->tam;
        it++;
    }

    return externa;
}

// Impresion memoria
void imprimirMapa(list<Bloque>& memoria){
    list<Bloque>::iterator it = memoria.begin();

    while(it != memoria.end()){
        if(it->libre) cout << "[Libre:" << it->tam << "]";
        else cout << "[" << it->proceso << ":" << it->tam << "]";
        it++;
    }
    cout << "\n";
    cout << "Fragmentacion Externa: " << fragmentacionExterna(memoria) << " Fragmentacion Interna: 0\n";
}

int main(int argc, char* argv[]){
    int tamMemoria = 0, tamProceso;
    string alg, filename, proceso;

    do {
        if(tamMemoria < 100){
            cout << "Ingrese el tamano total de memoria (>=100): ";
            cin >> tamMemoria;
        }
        if(cin.fail()){
            cin.clear();
            string tmp;
            getline(cin, tmp);
            tamMemoria = 0;
        }
    } while(tamMemoria < 100);

    do{
        if(alg != "FF" && alg != "BF" && alg != "WF"){
            cout << "Ingrese la politica (FF/BF/WF): ";
            cin >> alg;
            // Normalizar mayusculas
            for(char &c : alg) c = toupper(c);
        }
    } while(alg != "FF" && alg != "BF" && alg != "WF");

    cout << "Ingrese el nombre del archivo con operaciones: ";
    cin >> filename;

    ifstream file(filename.c_str());
    while(!file) {
        cout << "No se pudo abrir el archivo: " << filename << "\n";
        cout << "Ingrese nuevamente el nombre del archivo: ";
        cin >> filename;
        file.clear();
        file.open(filename.c_str());
    }

    int politica; // 0=FF, 1=BF, 2=WF

    if(alg == "FF") politica = 0;
    else if(alg == "BF") politica = 1;
    else if(alg == "WF") politica = 2;

    // Memoria inicial: un unico bloque libre que ocupa todo
    list<Bloque> memoriaTotal;
    Bloque inicial;
    inicial.inicio = 0;
    inicial.tam = tamMemoria;
    inicial.libre = true;
    inicial.proceso = "";
    memoriaTotal.push_back(inicial);

    char op;

    while(file >> op){
        if(op == 'A' || op == 'a'){
            file >> proceso >> tamProceso;
            if(tamProceso <= 0) cout << "Tamano invalido para " << proceso << ": " << tamProceso << "\n";
            
            else{
                int ok = asignar(memoriaTotal, politica, proceso, tamProceso);
                if(!ok) cout << "No hay suficiente memoria para " << proceso << " de " << tamProceso << "\n";
            }
        } 

        else if(op == 'L' || op == 'l'){
            file >> proceso;
            liberarProceso(memoriaTotal, proceso);
        } 
        
        else if (op == 'M' || op == 'm') imprimirMapa(memoriaTotal);
        
        else{
            string resto;
            getline(file, resto);
            cout << "Operacion desconocida: " << op << "\n";
        }
    }

    file.close();

    return 0;
}
