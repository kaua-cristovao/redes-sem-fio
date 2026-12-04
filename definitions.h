#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define MAX_NODES 30
#define MESSAGE_QUEUE_SIZE 5
#define MECHANICAL_STEP_INTERVAL 0.5 // Intervalo de tempo para o passo mecânico (em segundos)
#define NETWORK_STEP_INTERVAL 0.01 // Intervalo de tempo para o passo de rede (em segundos)
#define NETWORK_STEPS 20  

struct Link {
    int origin;
    int destination;
    double delay;
    double packetLoss;
    double bandwidth;
};

struct Point {
    double x;
    double y;
};

enum MessageTypes {
    HELLO_MESSAGE = 1,
    TC_MESSAGE = 2,
};

typedef union {
    struct {
        int origin;
    } helloPayload;
    struct {
        int originator;
        int source;
        int advertisedNeighbors[MAX_NODES];
        size_t advertisedNeighborsCount;
    } tcPayload;
} MessagePayload;

struct Message {
    MessageTypes type;
    MessagePayload payload;    
};

class Simulation;

class Node {
private:
    Message message_queue[MESSAGE_QUEUE_SIZE]; // Fila de mensagens que o nó recebeu e precisa processar
    double alcance; // Alcance circular do nó
    int vizinhos_estimados[MAX_NODES]; // id dos nós que este nó ACHA (pode estar errado) que são seus vizinhos.
    double last_hello_time[MAX_NODES]; // Tempo desde o último hello recebido por cada vizinho
    double last_send_hello_time;
    int qtd_vizinhos;
    int qtd_mensagens_na_fila;
    int id;
    Point position;
    Point velocity;
    double tempo_printar_vizinhos = 0;
public:
    int getId() const { return id; }
    Point getPosition() const { return position; }
    double getAlcance() const { return alcance; }
    Node(int id = 0, Point position = {0, 0}, Point velocity = {0, 0}, double alcance = 100.0);
    void receiveMessage(Message message, Link &link, const Simulation &sim); // O remetente chama essa função no nó destinatário
    void consumeQueue(const Simulation &sim); // Consome uma mensagem da fila de mensagens e envia para o destinatário. Funciona com protocolo OLSR
    void nosRealmenteAoAlcance(Node **lista_retorno, size_t &tamanho_real, const Simulation &sim); // Retorna uma lista contendo os nós dentro do alcance deste nó
    void nosAoAlcance(Node **lista_retorno, size_t &tamanho_real, const Simulation &sim); // Retorna uma lista contendo os nós que este nó acha que são vizinhos
    void move(double deltaTime); // Atualiza a posição do nó com base na velocidade e no tempo delta
    void networkStep(double deltaTime, Simulation &sim); // Atualizar eventos de rede, hello, envio de mensagens, etc
    void mechanicalStep(double deltaTime); // Atualizar a posição dos nós
};

class Simulation {
private:
    Node nodes[MAX_NODES];
    Link links[MAX_NODES * MAX_NODES]; // O link de i -> j pode ser diferente do link de j -> i por que o alcance deles pode ser diferente no futuro (diferença de potência Tx para potencia Rx)
    int soft_max_nodes;
    int simulation_seed; // Chamar std::srand(simulation_seed) no início da simulação para gerar números aleatórios consistentes
public:
    Simulation(int soft_max_nodes = MAX_NODES, const char* node_position_file = "", int random_seed = 0);
    void networkStep(double deltaTime); // Atualizar eventos de rede, hello, envio de mensagens, etc
    void mechanicalStep(double deltaTime); // Atualizar a posição dos nós
    void run(double duration);
    // void getSimulationSeed(int &seed) const;
    void getNodes(Node **node_list, size_t &node_count) const;
    void getLinks(Link **link_list, size_t &link_count) const;
    Link getLink(int origin, int destination) const;
};

void loadNodeFile(const char* filename, Node *node_list, int &soft_max_nodes);

#endif