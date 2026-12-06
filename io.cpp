#include "definitions.h"
#include <fstream>
#include <sstream>
#include <thread>

void loadNodeFile(const char* filename, Node *node_list, int &soft_max_nodes){
    // Por enquanto a geração é aleatória, mas futuramente será possível carregar de um arquivo
    int tamanho = 100;
    for (int i = 0; i < soft_max_nodes; i++) {
        // node_list[i] = Node(i, {static_cast<double>(std::rand() % 100), static_cast<double>(std::rand() % 100)}, {static_cast<double>(std::rand() % 10 - 5), static_cast<double>(std::rand() % 10 - 5)}, 50.0);
        node_list[i] = Node(i, {static_cast<double>(std::rand() % tamanho), static_cast<double>(std::rand() % tamanho)}, {0, 0}, 35.0);
    } 

    // std::ifstream input(node_position_file);
    // if (!input) {
    //     std::cerr << "Erro: nao foi possivel abrir o arquivo \"" << node_position_file << "\".\n";
    //     // Espera por 5 segundos para ser possível ver a mensagem de erro antes de encerrar o programa
    //     std::this_thread::sleep_for(std::chrono::seconds(5));
    //     std::exit(1);
    // }

    // while (std::getline(input, line)) {
    //     ++lineNumber;
    //     std::istringstream row(line);
    //     row >> std::ws;
    //     if (row.eof()) {
    //         continue;
    //     }

    //     int origin;
    //     int destination;
    //     double weight;
    //     std::string extra;
    //     if (!(row >> origin >> destination >> weight) || (row >> extra) ||
    //         !std::isfinite(weight) || weight < 0) {
    //         std::cerr << "Erro: linha " << lineNumber
    //                   << " invalida. Use: ORIGEM DESTINO PESO, com peso nao negativo.\n";
    //         return false;
    //     }

    //     graph[origin].push_back({destination, weight});
    //     graph[destination].push_back({origin, weight});
    //     links.push_back({origin, destination, weight});
    // }
}