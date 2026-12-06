#include "definitions.h"
#include "random"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>

void setLink(Node &node1, Node &node2, Link &link) {
    link.origin = node1.getId();
    link.destination = node2.getId();
    link.delay = 0.0;
    if (std::sqrt(std::pow(node1.getPosition().x - node2.getPosition().x, 2) + std::pow(node1.getPosition().y - node2.getPosition().y, 2)) <= node1.getAlcance())
    {
        link.packetLoss = 0.0;
        link.bandwidth = node2.getId() + node1.getId() + 1;
        // if (node1.getId() == 9 || node2.getId() == 9)
        // {
        //     link.bandwidth = 3;
        // }
    }
    else
    {
        link.packetLoss = 1.0;
        link.bandwidth = 0.0;
    }
    
}

Simulation::Simulation(int soft_max_nodes, const char* node_position_file, int random_seed) {

    this->soft_max_nodes = soft_max_nodes;
    this->simulation_seed = random_seed;
    std::srand(simulation_seed); // Inicializa o gerador de números aleatórios com a semente fornecida
    loadNodeFile(node_position_file, nodes, soft_max_nodes);
    for (int i = 0; i < soft_max_nodes; i++) {
        Node &node = nodes[i];
        for (int j = 0; j < soft_max_nodes; j++) {
            if (i == j) continue; // Evita criar link para si mesmo
            Node &other_node = nodes[j];
            Link &link = links[i * soft_max_nodes + j];
            setLink(node, other_node, link);
        }
    }
}

void Simulation::networkStep(double deltaTime){
    for (size_t i = 0; i < soft_max_nodes; i++)
    {
        Node &node = nodes[i];
        node.networkStep(deltaTime, *this);
    }
}

void Simulation::mechanicalStep(double deltaTime){
    for (size_t i = 0; i < soft_max_nodes; i++)
    {
        Node &node = nodes[i];
        node.mechanicalStep(deltaTime);
        std::cout << "No " << node.getId() << " se moveu para a posicao (" << node.getPosition().x << ", " << node.getPosition().y << ")\n";
    }
    for (int i = 0; i < soft_max_nodes; i++) {
        Node &node = nodes[i];
        for (int j = 0; j < soft_max_nodes; j++) {
            if (i == j) continue; // Evita criar link para si mesmo
            Node &other_node = nodes[j];
            Link &link = links[i * soft_max_nodes + j];
            setLink(node, other_node, link);
        }
    }
}
void Simulation::run(double duration){
    size_t frameIndex = 0;
    double simulationTime = 0;
    if (!generateGraphSvg(*this, frameIndex, simulationTime)) {
        std::cerr << "Falha ao gerar o SVG do quadro " << frameIndex << ".\n";
        return;
    }
    frameIndex++;

    while (duration > 0) {
        std::cout << "\n\nTempo restante da simulacao: " << duration << " segundos\n\n\n";
        for (size_t i = 0; i < NETWORK_STEPS; i++)
        {
            double step_duration = std::min(duration, NETWORK_STEP_INTERVAL);
            networkStep(step_duration);
            duration -= step_duration;
            simulationTime += step_duration;
        }

        if (duration > 0) {
            double step_duration = std::min(duration, MECHANICAL_STEP_INTERVAL);
            mechanicalStep(step_duration);
            duration -= step_duration;
            simulationTime += step_duration;
            if (!generateGraphSvg(*this, frameIndex, simulationTime)) {
                std::cerr << "Falha ao gerar o SVG do quadro " << frameIndex << ".\n";
                return;
            }
            frameIndex++;
        }

        for (size_t i = 0; i < soft_max_nodes; i++)
        {
            Node &node = nodes[i];
            node.printNodeData(*this);
        }
        // std::this_thread::sleep_for(std::chrono::seconds(1)); // Pequena pausa para evitar uso excessivo da CPU
        // std::cout << "Pressione ENTER para continuar...";
        // std::cin.get();
    }
}
// void Simulation::getSimulationSeed(int &seed) const;
void Simulation::getNodes(Node **node_list, size_t &node_count) const
{
    node_count = soft_max_nodes;
    for (size_t i = 0; i < node_count; i++)
    {
        node_list[i] = const_cast<Node*>(&nodes[i]);
    }
}
void Simulation::getLinks(Link **link_list, size_t &link_count) const
{
    link_count = soft_max_nodes * soft_max_nodes;
    for (size_t i = 0; i < link_count; i++)
    {
        link_list[i] = const_cast<Link*>(&links[i]);
    }
}
Link Simulation::getLink(int origin, int destination) const
{
    return links[origin * soft_max_nodes + destination];
}