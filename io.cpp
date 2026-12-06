#include "definitions.h"
#include <algorithm>
#include <cerrno>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

bool generateGraphSvg(const Simulation &sim, size_t frameIndex, double simulationTime)
{
    Node *nodes[MAX_NODES] = {};
    size_t nodeCount = MAX_NODES;
    sim.getNodes(nodes, nodeCount);

    Point positions[MAX_NODES] = {};
    bool nodeExists[MAX_NODES] = {};
    bool hasPosition = false;
    double minX = 0;
    double maxX = 0;
    double minY = 0;
    double maxY = 0;

    for (size_t i = 0; i < nodeCount; i++)
    {
        const int nodeId = nodes[i]->getId();
        if (nodeId < 0 || nodeId >= MAX_NODES)
        {
            continue;
        }

        positions[nodeId] = nodes[i]->getPosition();
        nodeExists[nodeId] = true;
        if (!hasPosition)
        {
            minX = maxX = positions[nodeId].x;
            minY = maxY = positions[nodeId].y;
            hasPosition = true;
        }
        else
        {
            minX = std::min(minX, positions[nodeId].x);
            maxX = std::max(maxX, positions[nodeId].x);
            minY = std::min(minY, positions[nodeId].y);
            maxY = std::max(maxY, positions[nodeId].y);
        }
    }

    const double canvasWidth = 960;
    const double canvasHeight = 720;
    const double margin = 70;
    const double nodeRadius = 21;
    const double spanX = std::max(1.0, maxX - minX);
    const double spanY = std::max(1.0, maxY - minY);
    const double scale = std::min(
        (canvasWidth - 2 * margin) / spanX,
        (canvasHeight - 2 * margin) / spanY);
    const double drawnWidth = (maxX - minX) * scale;
    const double drawnHeight = (maxY - minY) * scale;
    const double offsetX = (canvasWidth - drawnWidth) / 2;
    const double offsetY = (canvasHeight - drawnHeight) / 2;

    const auto toSvgX = [&](double x) {
        return offsetX + (x - minX) * scale;
    };
    const auto toSvgY = [&](double y) {
        return canvasHeight - offsetY - (y - minY) * scale;
    };

    const Link *graphLinks[MAX_NODES][MAX_NODES] = {};
    Link *simulationLinks[MAX_NODES * MAX_NODES] = {};
    size_t simulationLinkCount = MAX_NODES * MAX_NODES;
    sim.getLinks(simulationLinks, simulationLinkCount);

    if (nodeCount > 0)
    {
        for (size_t i = 0; i < simulationLinkCount; i++)
        {
            if (i / nodeCount == i % nodeCount || simulationLinks[i] == nullptr)
            {
                continue;
            }

            const Link *link = simulationLinks[i];
            if (link->origin < 0 || link->origin >= MAX_NODES ||
                link->destination < 0 || link->destination >= MAX_NODES ||
                !nodeExists[link->origin] || !nodeExists[link->destination] ||
                link->bandwidth <= 0 || link->packetLoss >= 1)
            {
                continue;
            }
            graphLinks[link->origin][link->destination] = link;
        }
    }

#ifdef _WIN32
    const char pathSeparator = '\\';
    if (_mkdir("svgs") != 0 && errno != EEXIST)
    {
        return false;
    }
#else
    const char pathSeparator = '/';
    if (mkdir("svgs", 0755) != 0 && errno != EEXIST)
    {
        return false;
    }
#endif

    std::ostringstream filename;
    filename << "svgs" << pathSeparator << "grafo_rede_"
             << std::setfill('0') << std::setw(4)
             << frameIndex << ".svg";
    std::ofstream output(filename.str());
    if (!output)
    {
        return false;
    }

    output << std::fixed << std::setprecision(2)
           << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << canvasWidth
           << "\" height=\"" << canvasHeight << "\" viewBox=\"0 0 "
           << canvasWidth << ' ' << canvasHeight << "\">\n"
           << "  <rect width=\"100%\" height=\"100%\" fill=\"#f8fafc\"/>\n"
           << "  <text x=\"" << canvasWidth / 2
           << "\" y=\"32\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
              "font-size=\"20\" font-weight=\"bold\" fill=\"#1e293b\">"
           << "Grafo real da rede - t=" << simulationTime << " s (quadro "
           << frameIndex << ")</text>\n";

    for (int origin = 0; origin < MAX_NODES; origin++)
    {
        for (int destination = origin + 1; destination < MAX_NODES; destination++)
        {
            const Link *link = graphLinks[origin][destination];
            if (link == nullptr || graphLinks[destination][origin] == nullptr)
            {
                continue;
            }

            const Point &originPosition = positions[origin];
            const Point &destinationPosition = positions[destination];
            const double x1 = toSvgX(originPosition.x);
            const double y1 = toSvgY(originPosition.y);
            const double x2 = toSvgX(destinationPosition.x);
            const double y2 = toSvgY(destinationPosition.y);
            const double middleX = (x1 + x2) / 2;
            const double middleY = (y1 + y2) / 2;
            output << "  <line x1=\"" << x1 << "\" y1=\"" << y1
                   << "\" x2=\"" << x2 << "\" y2=\"" << y2
                   << "\" stroke=\"#64748b\" stroke-width=\"2\"/>\n"
                   << "  <text x=\"" << middleX << "\" y=\"" << middleY - 5
                   << "\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
                      "font-size=\"12\" fill=\"#334155\">"
                   << link->bandwidth << "</text>\n";
        }
    }

    for (int nodeId = 0; nodeId < MAX_NODES; nodeId++)
    {
        if (!nodeExists[nodeId])
        {
            continue;
        }
        const double x = toSvgX(positions[nodeId].x);
        const double y = toSvgY(positions[nodeId].y);
        output << "  <circle cx=\"" << x << "\" cy=\"" << y
               << "\" r=\"" << nodeRadius
               << "\" fill=\"#2563eb\" stroke=\"#1e40af\" stroke-width=\"2\"/>\n"
               << "  <text x=\"" << x << "\" y=\"" << y + 5
               << "\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
                  "font-size=\"15\" font-weight=\"bold\" fill=\"white\">"
               << nodeId << "</text>\n";
    }

    output << "</svg>\n";
    return static_cast<bool>(output);
}

void loadNodeFile(const char* filename, Node *node_list, int &soft_max_nodes){
    // Por enquanto a geração é aleatória, mas futuramente será possível carregar de um arquivo
    int tamanho = 100;
    int vmax = 0;
    for (int i = 0; i < soft_max_nodes; i++) {
        Point vel = {static_cast<double>((std::rand() % 100 - 50) * vmax/50 ),static_cast<double>((std::rand() % 100 - 50) * vmax/50 )};
        //node_list[i] = Node(i, {static_cast<double>(std::rand() % 100), static_cast<double>(std::rand() % 100)}, {static_cast<double>(std::rand() % 10 - 5), static_cast<double>(std::rand() % 10 - 5)}, 50.0);
        node_list[i] = Node(i, {static_cast<double>(std::rand() % tamanho), static_cast<double>(std::rand() % tamanho)}, vel, 50.0);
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