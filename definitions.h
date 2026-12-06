#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#define MAX_NODES 15
#define MESSAGE_QUEUE_SIZE 15
#define MECHANICAL_STEP_INTERVAL 0.5 // Intervalo de tempo para o passo mecânico (em segundos)
#define NETWORK_STEP_INTERVAL 0.001 // Intervalo de tempo para o passo de rede (em segundos)
#define NETWORK_STEPS 20  
#define MAX_EVAL_ALTERNATIVES 5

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

struct Vizinho{
    int id;
    bool eh_mpr;
    Link link;
};

typedef struct {
    int origin;
    Vizinho vizinhos[MAX_NODES];
    size_t qtd_vizinhos;
} HelloPayload;

typedef union {
    HelloPayload helloPayload;
    struct {
        int originator;
        int source;
        int advertisedNeighbors[MAX_NODES];
        size_t advertisedNeighborsCount;
        Link links[MAX_NODES];
    } tcPayload;
} MessagePayload;

struct Message {
    MessageTypes type;
    MessagePayload payload;   
    double sendTime;
    int dedup_id; 
};

struct NodeControl{
    Link estimativa[MAX_NODES];
    int qtd;
    double last_hello_time[MAX_NODES];
};

struct Hop2Association {
    Link oneHopNeighbor;
    double last_hello_time;
};

struct Hop2Neighbor {
    int nodeId;
    Hop2Association associations[MAX_NODES];
    size_t associationsCount;
};

struct Hop2Control {
    Hop2Neighbor estimativa[MAX_NODES];
    size_t qtd;
};

struct TopologyEntry {
    int originator;
    int advertisedNeighbors[MAX_NODES];
    size_t advertisedNeighborsCount;
    Link links[MAX_NODES];
};

struct RouteEntry {
    int destination;
    int nextHop;
    int hopCount;
    double qualidade;
};

struct RoutingTable {
    RouteEntry routes[MAX_NODES];
    size_t routeCount;
};

class Simulation;

class Node {
private:
    Message message_queue[MESSAGE_QUEUE_SIZE]; // Fila de mensagens que o nó recebeu e precisa processar
    double alcance; // Alcance circular do nó
    NodeControl hop_1_control;
    Hop2Control hop_2_control;
    NodeControl meus_mprs;
    NodeControl mpr_selectors;
    TopologyEntry topology[MAX_NODES];
    size_t topologyCount;
    RoutingTable routingTable;
    int lastTcDedup[MAX_NODES];
    bool hasTcDedup[MAX_NODES];
    double last_send_hello_time;
    double last_send_tc_time;
    int tc_sequence;
    int qtd_mensagens_na_fila;
    int id;
    Point position;
    Point velocity;
    // double tempo_printar_vizinhos = 0;
    double internalTimer;
    void gerarTabelaLinks(Link ***links, size_t &tamanho_real, const Simulation &sim);
    void gerarAlternativas(int nodeId, Link ***links, size_t &tamanho_real, RouteEntry **routes, size_t &tamanho_real_routes, const Simulation &sim);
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
    void escolherMPRs(const Simulation &sim);
    void atualizarListaMeusMPRs(const HelloPayload &payload, const Simulation & sim);
    void gerarTCMessage(Message &m, const Simulation & sim);
    void printNodeData(const Simulation & sim);
    void gerarTabelaRoteamento(const Simulation &sim);
    Link getLink(const int id1, const int id2);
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

void beginGraphSvgAnimation();
void captureGraphSvgFrame(const Simulation &sim, double simulationTime);
bool saveGraphSvgAnimation();

void loadNodeFile(const char* filename, Node *node_list, int &soft_max_nodes);

#endif