#include "definitions.h"
#include "random"
#include <iostream>
#include <cmath>
Node::Node(int id, Point position, Point velocity, double alcance) {
    this->id = id;
    this->position = position;
    this->velocity = velocity;
    this->alcance = alcance;
    this->qtd_vizinhos = 0;
    this->qtd_mensagens_na_fila = 0;
    memset(this->vizinhos_estimados, -1, sizeof(this->vizinhos_estimados));
    memset(this->last_hello_time, 0, sizeof(this->last_hello_time));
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
        for (size_t i = 0; i < qtd_vizinhos; i++)
        {
            if (vizinhos_estimados[i] == processedMessage.payload.helloPayload.origin)
            {
                ja_vizinho = true;
                last_hello_time[processedMessage.payload.helloPayload.origin] = 0;
                break;
            }
        }
        if (!ja_vizinho)
        {
            vizinhos_estimados[qtd_vizinhos] = processedMessage.payload.helloPayload.origin;
            last_hello_time[qtd_vizinhos] = 0;
            qtd_vizinhos++;
            std::cout << "No " << processedMessage.payload.helloPayload.origin << " adicionado a lista de vizinhos do no " << id << "\n";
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
        std::cout << "Mensagem HELLO recebida do no " << message.payload.helloPayload.origin << "\n";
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

    for (size_t i = 0; i < qtd_vizinhos && i < tamanho_max; i++)
    {
        lista_retorno[i] = temp_lista[vizinhos_estimados[i]];
    }
    tamanho_real = qtd_vizinhos;
}

void Node::move(double deltaTime){
    // Atualiza a posição do no com base na velocidade e no tempo delta
    position.x += velocity.x * deltaTime;
    position.y += velocity.y * deltaTime;
}

void Node::networkStep(double deltaTime, Simulation &sim) {
    
    consumeQueue(sim);

    // Atualizar eventos de rede, hello, envio de mensagens, etc
    for (size_t i = 0; i < qtd_vizinhos; i++)
    {
        last_hello_time[vizinhos_estimados[i]] += deltaTime;
        if (last_hello_time[vizinhos_estimados[i]] > 10.0) // Se não recebeu hello em 10 segundos
        {
            std::cout << "No " << vizinhos_estimados[i] << " removido da lista de vizinhos do no " << id << " por inatividade.\n";
            // Remove o vizinho da lista
            for (size_t j = i; j < qtd_vizinhos - 1; j++)
            {
                vizinhos_estimados[j] = vizinhos_estimados[j + 1];
                last_hello_time[vizinhos_estimados[j]] = last_hello_time[vizinhos_estimados[j + 1]];
            }
            qtd_vizinhos--;
            i--; // Ajusta o índice apos a remoção
        }
    }

    last_send_hello_time += deltaTime;
    if (last_send_hello_time > 3.0) // Envia hello a cada 3 segundos
    {
        // Enviar mensagem hello para todos os vizinhos
        Message helloMessage;
        helloMessage.type = HELLO_MESSAGE;
        helloMessage.payload.helloPayload.origin = id;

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
        std::cout << "No " << id << " tem " << qtd_vizinhos << " vizinhos: ";
        for (size_t i = 0; i < qtd_vizinhos; i++)
        {
            std::cout << vizinhos_estimados[i] << " ";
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
    for (size_t i = 0; i < qtd_vizinhos; i++)
    {
        last_hello_time[vizinhos_estimados[i]] += deltaTime;
    }
}