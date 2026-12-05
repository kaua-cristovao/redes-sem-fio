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
    this->qtd_mensagens_na_fila = 0;
    this->last_send_hello_time = 0;
}

void Node::consumeQueue(const Simulation &sim) {
    // Implementação da função consumeQueue
    if (qtd_mensagens_na_fila == 0)
    {
        return; // Fila vazia, nada a consumir
    }
    Message processedMessage = message_queue[qtd_mensagens_na_fila - 1]; // Pega a última mensagem da fila
    if (processedMessage.type == HELLO_MESSAGE)
    {
        qtd_mensagens_na_fila--;
        std::cout << "Mensagem HELLO consumida pelo no " << id << "\n";
        bool ja_vizinho = false;
        for (size_t i = 0; i < hop_1_control.qtd; i++)
        {
            if (hop_1_control.estimativa[i] == processedMessage.payload.helloPayload.origin)
            {
                ja_vizinho = true;
                hop_1_control.last_hello_time[hop_1_control.estimativa[i]] = 0;
                break;
            }
        }
        if (!ja_vizinho)
        {
            hop_1_control.estimativa[hop_1_control.qtd] = processedMessage.payload.helloPayload.origin;
            hop_1_control.last_hello_time[processedMessage.payload.helloPayload.origin] = 0;
            hop_1_control.qtd++;
            std::cout << "No " << processedMessage.payload.helloPayload.origin << " adicionado a lista de vizinhos do no " << id << "\n";
        }

        for (size_t j = 0; j < processedMessage.payload.helloPayload.qtd_vizinhos; j++)
        {
            int twoHopId = processedMessage.payload.helloPayload.vizinhos[j];
            if (twoHopId == id || twoHopId == processedMessage.payload.helloPayload.origin)
            {
                continue; // Ignora a si mesmo
            }

            bool ja_vizinho_1_hop = false;
            for (size_t i = 0; i < hop_1_control.qtd; i++)
            {
                if (hop_1_control.estimativa[i] == twoHopId)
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
                if (hop2Neighbor.associations[i].oneHopNeighbor == processedMessage.payload.helloPayload.origin)
                {
                    hop2Neighbor.associations[i].last_hello_time = 0;
                    associationFound = true;
                    break;
                }
            }
            if (!associationFound)
            {
                if (hop2Neighbor.associationsCount < MAX_NODES)
                {
                    Hop2Association &association = hop2Neighbor.associations[hop2Neighbor.associationsCount++];
                    association.oneHopNeighbor = processedMessage.payload.helloPayload.origin;
                    association.last_hello_time = 0;
                }
            }
        }
        
        return;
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
            std::cout << " " << message.payload.helloPayload.vizinhos[i];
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
        lista_retorno[i] = temp_lista[hop_1_control.estimativa[i]];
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
        hop_1_control.last_hello_time[hop_1_control.estimativa[i]] += deltaTime;
        if (hop_1_control.last_hello_time[hop_1_control.estimativa[i]] > 10.0) // Se não recebeu hello em 10 segundos
        {
            int removedNeighbor = hop_1_control.estimativa[i];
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
                    if (hop2Neighbor.associations[associationIndex].oneHopNeighbor == removedNeighbor)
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

    last_send_hello_time += deltaTime;
    if (last_send_hello_time > 3.0) // Envia hello a cada 3 segundos
    {
        // Enviar mensagem hello para todos os vizinhos
        Message helloMessage;
        helloMessage.type = HELLO_MESSAGE;
        helloMessage.payload.helloPayload.origin = id;

        Node *vizinhos[MAX_NODES];
        size_t vizinhos_count = 0;
        this->nosAoAlcance(vizinhos, vizinhos_count, sim);
        for (size_t i = 0; i < vizinhos_count; i++)
        {
            helloMessage.payload.helloPayload.vizinhos[i] = vizinhos[i]->id;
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

    tempo_printar_vizinhos += deltaTime;
    if (tempo_printar_vizinhos > 1.0) // A cada 5 segundos
    {
        std::cout << "No " << id << " tem " << hop_1_control.qtd << " vizinhos: ";
        for (size_t i = 0; i < hop_1_control.qtd; i++)
        {
            std::cout << hop_1_control.estimativa[i] << " ";
        }
        std::cout << "\n";
        std::cout << "No " << id << " tem " << hop_2_control.qtd << " vizinhos 2 hop: ";
        for (size_t i = 0; i < hop_2_control.qtd; i++)
        {
            std::cout << hop_2_control.estimativa[i].nodeId << " (via ";
            for (size_t j = 0; j < hop_2_control.estimativa[i].associationsCount; j++)
            {
                std::cout << hop_2_control.estimativa[i].associations[j].oneHopNeighbor;
                if (j + 1 < hop_2_control.estimativa[i].associationsCount)
                {
                    std::cout << ",";
                }
            }
            std::cout << ") ";
        }
        std::cout << "\n";
        tempo_printar_vizinhos = 0;
    }
}

void Node::mechanicalStep(double deltaTime) {
    // Atualizar a posição do no com base na velocidade e no tempo delta
    move(deltaTime);
    tempo_printar_vizinhos += deltaTime;
    last_send_hello_time += deltaTime;
    for (size_t i = 0; i < hop_1_control.qtd; i++)
    {
        hop_1_control.last_hello_time[hop_1_control.estimativa[i]] += deltaTime;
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