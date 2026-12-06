#include "definitions.h"
#include <algorithm>
#include <cerrno>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace {

struct GraphSvgFrame {
    double simulationTime;
    Point positions[MAX_NODES];
    bool nodeExists[MAX_NODES];
    bool links[MAX_NODES][MAX_NODES];
    double bandwidth[MAX_NODES][MAX_NODES];
};

std::vector<GraphSvgFrame> graphSvgFrames;

bool ensureSvgOutputDirectory()
{
#ifdef _WIN32
    return _mkdir("svgs") == 0 || errno == EEXIST;
#else
    return mkdir("svgs", 0755) == 0 || errno == EEXIST;
#endif
}

}

void beginGraphSvgAnimation()
{
    graphSvgFrames.clear();
}

void captureGraphSvgFrame(const Simulation &sim, double simulationTime)
{
    GraphSvgFrame frame = {};
    frame.simulationTime = simulationTime;

    Node *nodes[MAX_NODES] = {};
    size_t nodeCount = MAX_NODES;
    sim.getNodes(nodes, nodeCount);
    for (size_t i = 0; i < nodeCount; i++)
    {
        const int nodeId = nodes[i]->getId();
        if (nodeId < 0 || nodeId >= MAX_NODES)
        {
            continue;
        }
        frame.positions[nodeId] = nodes[i]->getPosition();
        frame.nodeExists[nodeId] = true;
    }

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

            const Link &link = *simulationLinks[i];
            if (link.origin < 0 || link.origin >= MAX_NODES ||
                link.destination < 0 || link.destination >= MAX_NODES ||
                !frame.nodeExists[link.origin] || !frame.nodeExists[link.destination] ||
                link.bandwidth <= 0 || link.packetLoss >= 1)
            {
                continue;
            }
            frame.links[link.origin][link.destination] = true;
            frame.bandwidth[link.origin][link.destination] = link.bandwidth;
        }
    }

    graphSvgFrames.push_back(frame);
}

bool saveGraphSvgAnimation()
{
    if (graphSvgFrames.empty() || !ensureSvgOutputDirectory())
    {
        return false;
    }

    bool hasPosition = false;
    double minX = 0;
    double maxX = 0;
    double minY = 0;
    double maxY = 0;
    for (size_t i = 0; i < graphSvgFrames.size(); i++)
    {
        for (int nodeId = 0; nodeId < MAX_NODES; nodeId++)
        {
            if (!graphSvgFrames[i].nodeExists[nodeId])
            {
                continue;
            }
            const Point &position = graphSvgFrames[i].positions[nodeId];
            if (!hasPosition)
            {
                minX = maxX = position.x;
                minY = maxY = position.y;
                hasPosition = true;
            }
            else
            {
                minX = std::min(minX, position.x);
                maxX = std::max(maxX, position.x);
                minY = std::min(minY, position.y);
                maxY = std::max(maxY, position.y);
            }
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

#ifdef _WIN32
    const char pathSeparator = '\\';
#else
    const char pathSeparator = '/';
#endif
    std::ostringstream filename;
    filename << "svgs" << pathSeparator << "grafo_rede_animado.svg";
    std::ofstream output(filename.str());
    if (!output)
    {
        return false;
    }

    const double lastInterval = graphSvgFrames.size() > 1
        ? graphSvgFrames.back().simulationTime -
              graphSvgFrames[graphSvgFrames.size() - 2].simulationTime
        : 0.5;
    const double animationDuration = std::max(
        0.5,
        graphSvgFrames.back().simulationTime -
            graphSvgFrames.front().simulationTime + lastInterval);

    output << std::fixed << std::setprecision(6)
           << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << canvasWidth
           << "\" height=\"" << canvasHeight << "\" viewBox=\"0 0 "
           << canvasWidth << ' ' << canvasHeight << "\">\n"
           << "  <rect width=\"100%\" height=\"100%\" fill=\"#f8fafc\"/>\n";

    const size_t frameCount = graphSvgFrames.size();
    for (size_t frameIndex = 0; frameIndex < frameCount; frameIndex++)
    {
        const GraphSvgFrame &frame = graphSvgFrames[frameIndex];
        output << std::fixed << std::setprecision(6)
               << "  <g opacity=\"" << (frameIndex == 0 ? 1 : 0) << "\">\n"
               << "    <animate attributeName=\"opacity\" calcMode=\"discrete\" "
                  "repeatCount=\"indefinite\" dur=\""
               << animationDuration << "s\" values=\"";
        for (size_t keyIndex = 0; keyIndex <= frameCount; keyIndex++)
        {
            output << (keyIndex == frameIndex ? 1 : 0);
            if (keyIndex < frameCount)
            {
                output << ';';
            }
        }
        output << "\" keyTimes=\"";
        for (size_t keyIndex = 0; keyIndex < frameCount; keyIndex++)
        {
            const double keyTime =
                (graphSvgFrames[keyIndex].simulationTime -
                 graphSvgFrames.front().simulationTime) / animationDuration;
            output << keyTime << ';';
        }
        output << "1\"/>\n"
               << "    <text x=\"" << canvasWidth / 2
               << "\" y=\"32\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
                  "font-size=\"20\" font-weight=\"bold\" fill=\"#1e293b\">"
               << "Grafo real da rede - t=" << frame.simulationTime
               << " s (quadro " << frameIndex << ")</text>\n";

            output << std::fixed << std::setprecision(0);

        for (int origin = 0; origin < MAX_NODES; origin++)
        {
            for (int destination = origin + 1; destination < MAX_NODES; destination++)
            {
                if (!frame.links[origin][destination] ||
                    !frame.links[destination][origin])
                {
                    continue;
                }

                const Point &originPosition = frame.positions[origin];
                const Point &destinationPosition = frame.positions[destination];
                const double x1 = toSvgX(originPosition.x);
                const double y1 = toSvgY(originPosition.y);
                const double x2 = toSvgX(destinationPosition.x);
                const double y2 = toSvgY(destinationPosition.y);
                const double middleX = (x1 + x2) / 2;
                const double middleY = (y1 + y2) / 2;
                output << "    <line x1=\"" << x1 << "\" y1=\"" << y1
                       << "\" x2=\"" << x2 << "\" y2=\"" << y2
                       << "\" stroke=\"#64748b\" stroke-width=\"2\"/>\n"
                       << "    <text x=\"" << middleX << "\" y=\"" << middleY - 5
                       << "\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
                          "font-size=\"12\" fill=\"#334155\">"
                       << frame.bandwidth[origin][destination] << "</text>\n";
            }
        }

        for (int nodeId = 0; nodeId < MAX_NODES; nodeId++)
        {
            if (!frame.nodeExists[nodeId])
            {
                continue;
            }
            const double x = toSvgX(frame.positions[nodeId].x);
            const double y = toSvgY(frame.positions[nodeId].y);
            output << "    <circle cx=\"" << x << "\" cy=\"" << y
                   << "\" r=\"" << nodeRadius
                   << "\" fill=\"#2563eb\" stroke=\"#1e40af\" stroke-width=\"2\"/>\n"
                   << "    <text x=\"" << x << "\" y=\"" << y + 5
                   << "\" text-anchor=\"middle\" font-family=\"Arial, sans-serif\" "
                      "font-size=\"15\" font-weight=\"bold\" fill=\"white\">"
                   << nodeId << "</text>\n";
        }
        output << "  </g>\n";
    }

    output << "</svg>\n";
    output.close();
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