#include "definitions.h"
#include "random"
#include <iostream>
#include <cmath>
Node::Node(int id, Point position, Point velocity, double alcance) {
    this->id = id;
    this->position = position;
    this->velocity = velocity;
    this->alcance = alcance;
    memset(&this->hop_1_control,0, sizeof(this->hop_1_control));
    memset(&this->hop_2_control,0, sizeof(this->hop_2_control));
    memset(&this->meus_mprs,0, sizeof(this->meus_mprs));
    memset(&this->mpr_selectors,0, sizeof(this->mpr_selectors));
    memset(&this->topology,0, sizeof(this->topology));
    memset(&this->lastTcDedup,0, sizeof(this->lastTcDedup));
    memset(&this->hasTcDedup,0, sizeof(this->hasTcDedup));
    this->topologyCount = 0;
    memset(&this->routingTable,0, sizeof(this->routingTable));
    this->qtd_mensagens_na_fila = 0;
    this->last_send_hello_time = 0;
    this->last_send_tc_time = 0;
    this->tc_sequence = 0;
    this->internalTimer = 0;
}

void Node::consumeQueue(const Simulation &sim) {
    // Implementação da função consumeQueue
    if (qtd_mensagens_na_fila == 0)
    {
        return; // Fila vazia, nada a consumir
    }
    int index = 0;
    bool msg_valida = false;

    while (index < qtd_mensagens_na_fila)
    {
        if (message_queue[index].sendTime < internalTimer)
        {
            msg_valida = true;
            break;
        }
        index++;
    }
    if (!msg_valida)
    {
        return;
    }
    
    
    Message processedMessage = message_queue[index];
    for (int i = index; i < qtd_mensagens_na_fila - 1; i++)
    {
        message_queue[i] = message_queue[i + 1];
    }
    qtd_mensagens_na_fila--;

    if (processedMessage.type == HELLO_MESSAGE)
    {
        std::cout << "Mensagem HELLO consumida pelo no " << id << " vinda do no " << processedMessage.payload.helloPayload.origin <<"\n" ;
        bool ja_vizinho = false;
        for (size_t i = 0; i < hop_1_control.qtd; i++)
        {
            if (hop_1_control.estimativa[i].origin == processedMessage.payload.helloPayload.origin)
            {
                ja_vizinho = true;
                hop_1_control.last_hello_time[hop_1_control.estimativa[i].origin] = 0;
                hop_1_control.estimativa[i] = sim.getLink(processedMessage.payload.helloPayload.origin, id);
                std::cout << "no " << processedMessage.payload.helloPayload.origin <<" esta na posicao" << i << "da lista de vizinhos 1 hop\n" ;
                break;
            }
        }
        atualizarListaMeusMPRs(processedMessage.payload.helloPayload, sim);
        if (!ja_vizinho)
        {
            hop_1_control.estimativa[hop_1_control.qtd] =
                sim.getLink(processedMessage.payload.helloPayload.origin, id);
            hop_1_control.last_hello_time[processedMessage.payload.helloPayload.origin] = 0;
            hop_1_control.qtd++;
            std::cout << "No " << processedMessage.payload.helloPayload.origin << " adicionado a lista de vizinhos do no " << id << "\n";

            for (size_t hop2Index = 0; hop2Index < hop_2_control.qtd;)
            {
                if (hop_2_control.estimativa[hop2Index].nodeId == processedMessage.payload.helloPayload.origin)
                {
                    std::cout << "No " << processedMessage.payload.helloPayload.origin << " removido da lista de vizinhos 2 hop do no " << id << " por ser vizinho 1 hop.\n";
                    for (size_t k = hop2Index; k < hop_2_control.qtd - 1; k++)
                    {
                        hop_2_control.estimativa[k] = hop_2_control.estimativa[k + 1];
                    }
                    hop_2_control.qtd--;
                }
                else
                {
                    hop2Index++;
                }
            }
        }

        for (size_t j = 0; j < processedMessage.payload.helloPayload.qtd_vizinhos; j++)
        {
            int twoHopId = processedMessage.payload.helloPayload.vizinhos[j].id;
            if (twoHopId == id || twoHopId == processedMessage.payload.helloPayload.origin)
            {
                continue; // Ignora a si mesmo
            }

            bool ja_vizinho_1_hop = false;
            for (size_t i = 0; i < hop_1_control.qtd; i++)
            {
                if (hop_1_control.estimativa[i].origin == twoHopId)
                {
                    ja_vizinho_1_hop = true;
                    break;
                }
            }
            if (ja_vizinho_1_hop)
            {
                continue;
            }

            size_t hop2Index = hop_2_control.qtd;
            for (size_t i = 0; i < hop_2_control.qtd; i++)
            {
                if (hop_2_control.estimativa[i].nodeId == twoHopId)
                {
                    hop2Index = i;
                    break;
                }
            }

            if (hop2Index == hop_2_control.qtd)
            {
                if (hop_2_control.qtd >= MAX_NODES)
                {
                    continue;
                }
                hop_2_control.estimativa[hop2Index].nodeId = twoHopId;
                hop_2_control.estimativa[hop2Index].associationsCount = 0;
                hop_2_control.qtd++;
                std::cout << "No " << twoHopId << " adicionado a lista de vizinhos 2 hop do no " << id << "\n";
            }

            Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[hop2Index];
            bool associationFound = false;
            for (size_t i = 0; i < hop2Neighbor.associationsCount; i++)
            {
                if (hop2Neighbor.associations[i].oneHopNeighbor.origin == processedMessage.payload.helloPayload.origin)
                {
                    hop2Neighbor.associations[i].last_hello_time = 0;
                    hop2Neighbor.associations[i].oneHopNeighbor = sim.getLink(hop2Neighbor.associations[i].oneHopNeighbor.origin,twoHopId);
                    associationFound = true;
                    break;
                }
            }
            if (!associationFound)
            {
                if (hop2Neighbor.associationsCount < MAX_NODES)
                {
                    Hop2Association &association = hop2Neighbor.associations[hop2Neighbor.associationsCount++];
                    association.oneHopNeighbor = sim.getLink(processedMessage.payload.helloPayload.origin,twoHopId);
                    association.last_hello_time = 0;
                }
            }
        }

        // OLSR exige conjuntos disjuntos: remove qualquer nó de 2 hops
        // que tenha sido promovido a vizinho de 1 hop.
        for (size_t hop2Index = 0; hop2Index < hop_2_control.qtd;)
        {
            bool isOneHopNeighbor = false;
            for (size_t i = 0; i < hop_1_control.qtd; i++)
            {
                if (hop_1_control.estimativa[i].origin == hop_2_control.estimativa[hop2Index].nodeId)
                {
                    isOneHopNeighbor = true;
                    break;
                }
            }

            if (isOneHopNeighbor)
            {
                for (size_t k = hop2Index; k < hop_2_control.qtd - 1; k++)
                {
                    hop_2_control.estimativa[k] = hop_2_control.estimativa[k + 1];
                }
                hop_2_control.qtd--;
            }
            else
            {
                hop2Index++;
            }
        }
        
        return;
    }
    else if (processedMessage.type == TC_MESSAGE)
    {
        const int originator = processedMessage.payload.tcPayload.originator;
        const int source = processedMessage.payload.tcPayload.source;
        const size_t advertisedCount =
            processedMessage.payload.tcPayload.advertisedNeighborsCount;

        if (originator < 0 || originator >= MAX_NODES)
        {
            std::cerr << "Mensagem TC invalida recebida pelo no " << id << ".\n";
            return;
        }

        if (hasTcDedup[originator] &&
            lastTcDedup[originator] == processedMessage.dedup_id)
        {
            std::cout << "Mensagem TC duplicada do originador " << originator
                      << " descartada pelo no " << id << "\n";
            return;
        }
        lastTcDedup[originator] = processedMessage.dedup_id;
        hasTcDedup[originator] = true;

        size_t topologyIndex = topologyCount;
        for (size_t i = 0; i < topologyCount; i++)
        {
            if (topology[i].originator == originator)
            {
                topologyIndex = i;
                break;
            }
        }

        if (topologyIndex == topologyCount)
        {
            if (topologyCount >= MAX_NODES)
            {
                std::cerr << "Base de topologia cheia no no " << id << ".\n";
                return;
            }
            topology[topologyIndex].originator = originator;
            topologyCount++;
        }

        topology[topologyIndex].advertisedNeighborsCount =
            advertisedCount > MAX_NODES ? MAX_NODES : advertisedCount;
        for (size_t i = 0; i < topology[topologyIndex].advertisedNeighborsCount; i++)
        {
            topology[topologyIndex].advertisedNeighbors[i] =
                processedMessage.payload.tcPayload.advertisedNeighbors[i];
            topology[topologyIndex].links[i] = processedMessage.payload.tcPayload.links[i];
        }

        std::cout << "No " << id << " armazenou a TC do originador " << originator
                  << ", anunciando os MPR selectors: ";
        for (size_t i = 0; i < topology[topologyIndex].advertisedNeighborsCount; i++)
        {
            std::cout << topology[topologyIndex].advertisedNeighbors[i] << " ";
        }
        std::cout << "\n";

        bool selectedAsMprBySource = false;
        for (size_t i = 0; i < mpr_selectors.qtd; i++)
        {
            if (mpr_selectors.estimativa[i].origin == source)
            {
                selectedAsMprBySource = true;
                break;
            }
        }

        if (originator != id && selectedAsMprBySource)
        {
            Message forwardedMessage = processedMessage;
            forwardedMessage.payload.tcPayload.source = id;
            forwardedMessage.sendTime = internalTimer;

            Node *broadcastList[MAX_NODES];
            size_t broadcastCount = 0;
            nosRealmenteAoAlcance(broadcastList, broadcastCount, sim);

            std::cout << "No " << id << " retransmitiu a TC do originador "
                      << originator << "\n";
            for (size_t i = 0; i < broadcastCount; i++)
            {
                Link link = sim.getLink(id, broadcastList[i]->getId());
                broadcastList[i]->receiveMessage(forwardedMessage, link, sim);
            }
        }
    }
    
}

void Node::receiveMessage(Message message, Link &link, const Simulation &sim) {
    // Implementação da função receiveMessage
    if (std::rand() % 100 < link.packetLoss * 100) {
        // Simula perda de pacote
        std::cerr << "Pacote perdido!\n";
        return;
    }
    qtd_mensagens_na_fila++;
    if (qtd_mensagens_na_fila > MESSAGE_QUEUE_SIZE) {
        std::cerr << "Fila de mensagens cheia! Mensagem descartada.\n";
        qtd_mensagens_na_fila = MESSAGE_QUEUE_SIZE; // Limita a quantidade de mensagens na fila
        return;
    }
    this->message_queue[qtd_mensagens_na_fila - 1] = message; // Adiciona a mensagem a fila
    std::cout << "Mensagem recebida pelo no " << id << ": " << message.type << "\n";
    switch (message.type)
    {
    case HELLO_MESSAGE:{
        std::cout << "Mensagem HELLO recebida do no " << message.payload.helloPayload.origin << ", que tem como vizinhos os nos: ";
        for (size_t i = 0; i < message.payload.helloPayload.qtd_vizinhos; i++)
        {
            std::cout << " " << message.payload.helloPayload.vizinhos[i].id;
        }
        std::cout << "\n";
        break;
    }
    case TC_MESSAGE:{
        std::cout << "Mensagem TC recebida do no " << message.payload.tcPayload.originator << "\n";
        break;
    }
    
    default:
        break;
    }
    
}

void Node::nosRealmenteAoAlcance(Node **lista_retorno, size_t &tamanho_real, const Simulation &sim) {
    // Implementação da função nosRealmenteAoAlcance

    Node *temp_lista[MAX_NODES];
    size_t tamanho_max = MAX_NODES;
    sim.getNodes(temp_lista, tamanho_max);

    for (size_t i = 0; i < tamanho_max; i++)
    {
        double distancia = std::sqrt(std::pow(temp_lista[i]->position.x - position.x, 2) + std::pow(temp_lista[i]->position.y - position.y, 2));
        if (distancia <= alcance && temp_lista[i]->id != id) // Exclui o próprio nó
        {
            lista_retorno[tamanho_real] = temp_lista[i];
            tamanho_real++;
        }
    }
}

void Node::nosAoAlcance(Node **lista_retorno, size_t &tamanho_real, const Simulation &sim) {
    // Implementação da função nosAoAlcance

    Node *temp_lista[MAX_NODES];
    size_t tamanho_max = MAX_NODES;
    sim.getNodes(temp_lista, tamanho_max);

    for (size_t i = 0; i < hop_1_control.qtd && i < tamanho_max; i++)
    {
        lista_retorno[i] = temp_lista[hop_1_control.estimativa[i].origin];
    }
    tamanho_real = hop_1_control.qtd;
}

void Node::move(double deltaTime){
    // Atualiza a posição do no com base na velocidade e no tempo delta
    position.x += velocity.x * deltaTime;
    position.y += velocity.y * deltaTime;
}

void Node::networkStep(double deltaTime, Simulation &sim) {
    
    consumeQueue(sim);

    // Atualizar eventos de rede, hello, envio de mensagens, etc
    for (size_t i = 0; i < hop_1_control.qtd; i++)
    {
        hop_1_control.last_hello_time[hop_1_control.estimativa[i].origin] += deltaTime;
        if (hop_1_control.last_hello_time[hop_1_control.estimativa[i].origin] > 10.0) // Se não recebeu hello em 10 segundos
        {
            int removedNeighbor = hop_1_control.estimativa[i].origin;
            std::cout << "No " << removedNeighbor << " removido da lista de vizinhos do no " << id << " por inatividade.\n";
            // Remove o vizinho da lista
            for (size_t j = i; j < hop_1_control.qtd - 1; j++)
            {
                hop_1_control.estimativa[j] = hop_1_control.estimativa[j + 1];
            }
            hop_1_control.qtd--;

            for (size_t hop2Index = 0; hop2Index < hop_2_control.qtd;)
            {
                Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[hop2Index];
                for (size_t associationIndex = 0; associationIndex < hop2Neighbor.associationsCount;)
                {
                    if (hop2Neighbor.associations[associationIndex].oneHopNeighbor.origin == removedNeighbor)
                    {
                        for (size_t k = associationIndex; k < hop2Neighbor.associationsCount - 1; k++)
                        {
                            hop2Neighbor.associations[k] = hop2Neighbor.associations[k + 1];
                        }
                        hop2Neighbor.associationsCount--;
                    }
                    else
                    {
                        associationIndex++;
                    }
                }

                if (hop2Neighbor.associationsCount == 0)
                {
                    std::cout << "No " << hop2Neighbor.nodeId << " removido da lista de vizinhos 2 hop do no " << id << " por inatividade.\n";
                    for (size_t k = hop2Index; k < hop_2_control.qtd - 1; k++)
                    {
                        hop_2_control.estimativa[k] = hop_2_control.estimativa[k + 1];
                    }
                    hop_2_control.qtd--;
                }
                else
                {
                    hop2Index++;
                }
            }
            i--; // Ajusta o índice apos a remoção
        }
    }

    for (size_t hop2Index = 0; hop2Index < hop_2_control.qtd;)
    {
        Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[hop2Index];
        for (size_t associationIndex = 0; associationIndex < hop2Neighbor.associationsCount;)
        {
            hop2Neighbor.associations[associationIndex].last_hello_time += deltaTime;
            if (hop2Neighbor.associations[associationIndex].last_hello_time > 10.0)
            {
                for (size_t k = associationIndex; k < hop2Neighbor.associationsCount - 1; k++)
                {
                    hop2Neighbor.associations[k] = hop2Neighbor.associations[k + 1];
                }
                hop2Neighbor.associationsCount--;
            }
            else
            {
                associationIndex++;
            }
        }

        if (hop2Neighbor.associationsCount == 0)
        {
            std::cout << "No " << hop2Neighbor.nodeId << " removido da lista de vizinhos 2 hop do no " << id << " por inatividade.\n";
            for (size_t k = hop2Index; k < hop_2_control.qtd - 1; k++)
            {
                hop_2_control.estimativa[k] = hop_2_control.estimativa[k + 1];
            }
            hop_2_control.qtd--;
        }
        else
        {
            hop2Index++;
        }
    }

    escolherMPRs(sim);
    gerarTabelaRoteamento(sim);

    last_send_hello_time += deltaTime;
    if (last_send_hello_time > 3.0) // Envia hello a cada 3 segundos
    {
        // Enviar mensagem hello para todos os vizinhos
        Message helloMessage;
        helloMessage.type = HELLO_MESSAGE;
        helloMessage.payload.helloPayload.origin = id;
        helloMessage.sendTime = internalTimer;

        Node *vizinhos[MAX_NODES];
        size_t vizinhos_count = 0;
        this->nosAoAlcance(vizinhos, vizinhos_count, sim);
        for (size_t i = 0; i < vizinhos_count; i++)
        {
            helloMessage.payload.helloPayload.vizinhos[i].id = vizinhos[i]->id;
            helloMessage.payload.helloPayload.vizinhos[i].eh_mpr = false;
            for (size_t j = 0; j < meus_mprs.qtd; j++)
            {
                if (meus_mprs.estimativa[j].origin == vizinhos[i]->id)
                {
                    helloMessage.payload.helloPayload.vizinhos[i].eh_mpr = true;
                    break;
                }
            }
        }
        helloMessage.payload.helloPayload.qtd_vizinhos = vizinhos_count;
        
        Node *broadcast_list[MAX_NODES];
        size_t broadcast_count = 0;
        this->nosRealmenteAoAlcance(broadcast_list, broadcast_count, sim);
        for (size_t i = 0; i < broadcast_count; i++)
        {
            std::cout << "No " << id << " enviou HELLO para o no " << broadcast_list[i]->id << "\n";
            Link link = sim.getLink(id, broadcast_list[i]->id);
            broadcast_list[i]->receiveMessage(helloMessage, link, sim);
        }
        
        last_send_hello_time = 0;
    }

    last_send_tc_time += deltaTime;
    if (last_send_tc_time > 5.0 && mpr_selectors.qtd > 0) // Envia tc a cada 5 segundos
    {
        // Enviar mensagem tc para todos os vizinhos
        Message tcMessage;
        gerarTCMessage(tcMessage, sim);

        Node *broadcast_list[MAX_NODES];
        size_t broadcast_count = 0;
        this->nosRealmenteAoAlcance(broadcast_list, broadcast_count, sim);
        for (size_t i = 0; i < broadcast_count; i++)
        {
            std::cout << "No " << id << " enviou TC para o no " << broadcast_list[i]->id << "\n";
            Link link = sim.getLink(id, broadcast_list[i]->id);
            broadcast_list[i]->receiveMessage(tcMessage, link, sim);
        }
        
        last_send_tc_time = 0;
    }

    internalTimer +=deltaTime;
}

double getQuality(const Link &link){
    return link.bandwidth;
}

double calcQuality(const Link &link1, const Link &link2){
    return std::min(link1.bandwidth,link2.bandwidth);
}

double calcQuality(double q1, double q2){
    return std::min(q1,q2);
}

bool ehMelhor(double q1, double q2){
    return q1 > q2;
}

double piorQualidade(){return 0;}

void Node::gerarTabelaRoteamento(const Simulation &sim)
{
    memset(&routingTable,0,sizeof(routingTable));

    int pulos = 1;
    bool adicao = false;
    do
    {
        adicao = false;
        if (pulos == 1)
        {
            for (size_t i = 0; i < hop_1_control.qtd; i++)
            {
                bool routeExists = false;
                for (size_t j = 0; j < routingTable.routeCount; j++)
                {
                    if (routingTable.routes[j].destination == hop_1_control.estimativa[i].origin)
                    {
                        routeExists = true;
                        break;
                    }
                }
                if (routeExists || routingTable.routeCount >= MAX_NODES)
                {
                    continue;
                }

                routingTable.routes[routingTable.routeCount].destination = hop_1_control.estimativa[i].origin;
                routingTable.routes[routingTable.routeCount].nextHop = hop_1_control.estimativa[i].origin;
                routingTable.routes[routingTable.routeCount].hopCount = 1;
                routingTable.routes[routingTable.routeCount].qualidade =
                    getQuality(sim.getLink(id, hop_1_control.estimativa[i].origin));
                routingTable.routeCount++;
                adicao = true;
            }
        }
        else if (pulos == 2)
        {
            for (size_t i = 0; i < hop_2_control.qtd; i++)
            {
                if (hop_2_control.estimativa[i].associationsCount > 0)
                {
                    bool routeExists = false;
                    for (size_t k = 0; k < routingTable.routeCount; k++)
                    {
                        if (routingTable.routes[k].destination == hop_2_control.estimativa[i].nodeId)
                        {
                            routeExists = true;
                            break;
                        }
                    }
                    if (routeExists || routingTable.routeCount >= MAX_NODES)
                    {
                        continue;
                    }

                    double best_quality = piorQualidade();
                    size_t idx = 0;
                    bool foundRoute = false;
                    for (size_t j = 0; j < hop_2_control.estimativa[i].associationsCount; j++)
                    {
                        Link link1 = hop_2_control.estimativa[i].associations[j].oneHopNeighbor;
                        size_t k = 0;
                        for (; k < hop_1_control.qtd; k++)
                        {
                            if (hop_1_control.estimativa[k].origin == link1.origin)
                            {
                                break;
                            }
                        }
                        if (k == hop_1_control.qtd)
                        {
                            continue;
                        }

                        Link firstHopLink = sim.getLink(id, hop_1_control.estimativa[k].origin);
                        double quality = calcQuality(link1, firstHopLink);
                        if (ehMelhor(quality, best_quality))
                        {
                            best_quality = quality;
                            idx = j;
                            foundRoute = true;
                        }
                    }
                    if (!foundRoute)
                    {
                        continue;
                    }

                    routingTable.routes[routingTable.routeCount].destination = hop_2_control.estimativa[i].nodeId;
                    routingTable.routes[routingTable.routeCount].nextHop =
                        hop_2_control.estimativa[i].associations[idx].oneHopNeighbor.origin;
                    routingTable.routes[routingTable.routeCount].hopCount = 2;
                    routingTable.routes[routingTable.routeCount].qualidade = best_quality;
                    routingTable.routeCount++;
                    adicao = true;
                }
            }
        }
        else
        {
            // std::cout << " calculo do roteamento do no " << id << "\n";
            for (size_t i = 0; i < topologyCount; i++)
            {
                int originator = topology[i].originator;
                for (size_t j = 0; j < topology[i].advertisedNeighborsCount; j++)
                {
                    int neighborId = topology[i].advertisedNeighbors[j];
                    double qualidade = getQuality(topology[i].links[j]);
                    if (neighborId == id || routingTable.routeCount >= MAX_NODES)
                    {
                        continue;
                    }
                    
                    bool tenho_rota_origem = false;
                    double best_quality = piorQualidade();
                    size_t k_rota_origem = 0;
                    for (size_t k = 0; k < routingTable.routeCount; k++)
                    {
                        if (routingTable.routes[k].destination == originator && routingTable.routes[k].hopCount == pulos - 1)
                        {
                            double candidateQuality = calcQuality(routingTable.routes[k].qualidade, qualidade);
                            if (ehMelhor(candidateQuality, best_quality))
                            {
                                best_quality = candidateQuality;
                                k_rota_origem = k;
                                tenho_rota_origem = true;
                            }
                        }
                    }
                    if (tenho_rota_origem)
                    {
                        size_t destinationRoute = routingTable.routeCount;
                        for (size_t k = 0; k < routingTable.routeCount; k++)
                        {
                            if (routingTable.routes[k].destination == neighborId)
                            {
                                destinationRoute = k;
                                break;
                            }
                        }

                        if (destinationRoute == routingTable.routeCount)
                        {
                            routingTable.routes[destinationRoute].destination = neighborId;
                            routingTable.routes[destinationRoute].nextHop =
                                routingTable.routes[k_rota_origem].nextHop;
                            routingTable.routes[destinationRoute].hopCount = pulos;
                            routingTable.routes[destinationRoute].qualidade = best_quality;
                            routingTable.routeCount++;
                            adicao = true;
                        }
                        else if (routingTable.routes[destinationRoute].hopCount == pulos &&
                                 ehMelhor(best_quality, routingTable.routes[destinationRoute].qualidade))
                        {
                            routingTable.routes[destinationRoute].nextHop =
                                routingTable.routes[k_rota_origem].nextHop;
                            routingTable.routes[destinationRoute].qualidade = best_quality;
                            adicao = true;
                        }
                    }
                }
            }
        }
        pulos++;
    } while (adicao);
    
}

void Node::printNodeData(const Simulation & sim){

    std::cout << "No " << id << " tem " << hop_1_control.qtd << " vizinhos: ";
    for (size_t i = 0; i < hop_1_control.qtd; i++)
    {
        std::cout << hop_1_control.estimativa[i].origin << " ";
    }
    std::cout << "\n";
    std::cout << "No " << id << " tem " << hop_2_control.qtd << " vizinhos 2 hop: ";
    for (size_t i = 0; i < hop_2_control.qtd; i++)
    {
        std::cout << hop_2_control.estimativa[i].nodeId << " (via ";
        for (size_t j = 0; j < hop_2_control.estimativa[i].associationsCount; j++)
        {
            std::cout << hop_2_control.estimativa[i].associations[j].oneHopNeighbor.origin;
            if (j + 1 < hop_2_control.estimativa[i].associationsCount)
            {
                std::cout << ",";
            }
        }
        std::cout << ") ";
    }
    std::cout << "\nNo " << id << " tem " << meus_mprs.qtd << " MPRs: ";
    for (size_t i = 0; i < meus_mprs.qtd; i++)
    {
        std::cout << meus_mprs.estimativa[i].origin << " ";
    }
    std::cout << "\nNo " << id << " foi escolhido como MPR por " << mpr_selectors.qtd << " nos: ";
    for (size_t i = 0; i < mpr_selectors.qtd; i++)
    {
        std::cout << mpr_selectors.estimativa[i].origin << " ";
    }
    std::cout << "\nNo " << id << " sabe da topologia de " << topologyCount << " nos:\n ";
    for (size_t i = 0; i < topologyCount; i++)
    {
        std::cout << " * No: " << topology[i].originator << " tem "<< topology[i].advertisedNeighborsCount << " MPRs: ";
        for (size_t j = 0; j < topology[i].advertisedNeighborsCount; j++)
        {
            std::cout << " " << topology[i].advertisedNeighbors[j] << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\nNo " << id << " tabela de roteamento:\n";
    std::cout << "Destino | Proximo salto | Saltos | Qualidade\n";
    for (size_t i = 0; i < routingTable.routeCount; i++)
    {
        const RouteEntry &route = routingTable.routes[i];
        std::cout << "  " << route.destination << " | "  << route.nextHop << " | " << route.hopCount << " | " << route.qualidade << "\n";
    }
    std::cout << "\n";
    
}

void Node::mechanicalStep(double deltaTime) {
    // Atualizar a posição do no com base na velocidade e no tempo delta
    move(deltaTime);
    last_send_hello_time += deltaTime;
    last_send_tc_time += deltaTime;
    internalTimer +=deltaTime;
    for (size_t i = 0; i < hop_1_control.qtd; i++)
    {
        hop_1_control.last_hello_time[hop_1_control.estimativa[i].origin] += deltaTime;
    }
    for (size_t hop2Index = 0; hop2Index < hop_2_control.qtd; hop2Index++)
    {
        Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[hop2Index];
        for (size_t associationIndex = 0; associationIndex < hop2Neighbor.associationsCount; associationIndex++)
        {
            hop2Neighbor.associations[associationIndex].last_hello_time += deltaTime;
        }
    }
}

void Node::escolherMPRs(const Simulation &sim) {
    memset(&meus_mprs, 0, sizeof(meus_mprs));

    bool covered[MAX_NODES] = {};
    int selected[MAX_NODES] = {};
    size_t selectedCount = 0;

    // Escolher nós de 1 hop que são o único caminho para um nó N de 2 hops.
    for (size_t i = 0; i < hop_2_control.qtd; i++)
    {
        Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[i];
        if (hop2Neighbor.associationsCount != 1)
        {
            continue;
        }

        int candidateId = hop2Neighbor.associations[0].oneHopNeighbor.origin;
        covered[i] = true;

        bool alreadySelected = false;
        for (size_t j = 0; j < selectedCount; j++)
        {
            if (selected[j] == candidateId)
            {
                alreadySelected = true;
                break;
            }
        }

        if (!alreadySelected)
        {
            selected[selectedCount++] = candidateId;
        }
    }

    // Regra 2: enquanto existirem nós de 2 hops descobertos, escolha o candidato
    // que cobre mais deles. Empate: o primeiro processado
    bool hasUncovered = true;
    while (hasUncovered)
    {
        // Checar se selecionamos todos os nós de 2 hops
        hasUncovered = false;
        for (size_t i = 0; i < hop_2_control.qtd; i++)
        {
            if (!covered[i])
            {
                hasUncovered = true;
                break;
            }
        }
        if (!hasUncovered)
        {
            break;
        }

        int bestCandidate = -1;
        size_t bestCoverage = 0;

        for (size_t i = 0; i < hop_1_control.qtd; i++)
        {
            int candidateId = hop_1_control.estimativa[i].origin;

            bool alreadySelected = false;
            for (size_t j = 0; j < selectedCount; j++)
            {
                if (selected[j] == candidateId)
                {
                    alreadySelected = true;
                    break;
                }
            }
            if (alreadySelected)
            {
                continue;
            }

            size_t coverage = 0;
            for (size_t j = 0; j < hop_2_control.qtd; j++)
            {
                if (covered[j])
                {
                    continue;
                }

                Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[j];
                for (size_t k = 0; k < hop2Neighbor.associationsCount; k++)
                {
                    if (hop2Neighbor.associations[k].oneHopNeighbor.origin == candidateId)
                    {
                        coverage++;
                        break;
                    }
                }
            }

            if (coverage == 0)
            {
                continue;
            }

        
            if (coverage > bestCoverage)
            {
                bestCandidate = candidateId;
                bestCoverage = coverage;
            }
        }

        if (bestCandidate < 0)
        {
            break;
        }

        selected[selectedCount++] = bestCandidate;
        for (size_t i = 0; i < hop_2_control.qtd; i++)
        {
            if (covered[i])
            {
                continue;
            }

            Hop2Neighbor &hop2Neighbor = hop_2_control.estimativa[i];
            for (size_t j = 0; j < hop2Neighbor.associationsCount; j++)
            {
                if (hop2Neighbor.associations[j].oneHopNeighbor.origin == bestCandidate)
                {
                    covered[i] = true;
                    break;
                }
            }
        }
    }

    meus_mprs.qtd = static_cast<int>(selectedCount);
    for (size_t i = 0; i < selectedCount; i++)
    {
        meus_mprs.estimativa[i].origin = selected[i];
    }
}

void Node::atualizarListaMeusMPRs(const HelloPayload &hello , const Simulation &sim){
    bool me_achei_nos_vizinhos = false;
    bool achei_ele_no_mpr = false;
    bool sou_mpr_dele = false;

    size_t meu_index = 0;
    size_t index_dele = 0;
    for (size_t i = 0; i < hello.qtd_vizinhos; i++)
    {
        Vizinho viz = hello.vizinhos[i];
        if (viz.id == id)
        {
            me_achei_nos_vizinhos = true;
            sou_mpr_dele = viz.eh_mpr;
            meu_index = i;
            break;
        }
    }

    for (size_t i = 0; i < mpr_selectors.qtd; i++)
    {
        if (mpr_selectors.estimativa[i].origin == hello.origin)
        {
            achei_ele_no_mpr = true;
            index_dele = i;
            break;
        }
    }

    // if (me_achei_nos_vizinhos && achei_ele_no_mpr && sou_mpr_dele){
    //     // Nada a fazer
    // }
    // else 
    if (achei_ele_no_mpr && ((me_achei_nos_vizinhos && !sou_mpr_dele) || !me_achei_nos_vizinhos)){
        // Não sou mais mpr dele
        for (size_t i = 0; i < mpr_selectors.qtd; i++)
        {
            if (mpr_selectors.estimativa[i].origin == hello.origin) // Se não recebeu hello em 10 segundos
            {
                std::cout << "No " << mpr_selectors.estimativa[i].origin << " removido da lista de mpr selectors do no " << id << ".\n";
                // Remove o vizinho da lista
                for (size_t j = i; j < mpr_selectors.qtd - 1; j++)
                {
                    mpr_selectors.estimativa[j] = mpr_selectors.estimativa[j + 1];
                }
                mpr_selectors.qtd--;
                break;
            }
        }
    }
    else if (me_achei_nos_vizinhos && !achei_ele_no_mpr && sou_mpr_dele){
        // Virei mpr dele
        mpr_selectors.estimativa[mpr_selectors.qtd].origin = hello.origin;
        mpr_selectors.qtd++;
    }
    // else if (me_achei_nos_vizinhos && !achei_ele_no_mpr && !sou_mpr_dele){
    //     // Nada a fazer
    // }
    
}

void Node::gerarTCMessage(Message &m, const Simulation & sim){
    m.type = TC_MESSAGE;

    auto &tc = m.payload.tcPayload;

    tc.originator = id;
    tc.source = id;

    tc.advertisedNeighborsCount = mpr_selectors.qtd;

    for (int i = 0; i < mpr_selectors.qtd; i++) {
        tc.advertisedNeighbors[i] = mpr_selectors.estimativa[i].origin;
        tc.links[i] = sim.getLink(id, mpr_selectors.estimativa[i].origin);
    }

    m.sendTime = internalTimer; 
    tc_sequence++;
    m.dedup_id = id * 100000 + tc_sequence;
}