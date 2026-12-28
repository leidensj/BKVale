#pragma once

#include <QByteArray>
#include <QDate>
#include <QList>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QTcpSocket>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>

// Um item do desenho da etiqueta, em pontos (8 pontos = 1 mm, 203 dpi).
// A mesma lista é usada para gerar o ZPL, o PPLB e a pré-visualização,
// então a prévia sempre mostra o mesmo layout que vai para a impressora.
struct ElementoEtiqueta
{
    enum class Tipo { Caixa, Texto };
    Tipo tipo = Tipo::Texto;
    int x = 0, y = 0;
    int largura = 0;        // Caixa: largura. Texto: largura do bloco (0 = sem bloco)
    int altura = 0;         // Caixa: altura. Texto: altura da fonte
    QString texto;
    int linhas = 1;         // máximo de linhas (quebra automática)
    bool centralizado = false;
    bool reverso = false;   // texto branco sobre preto (^FR)
};

// Etiqueta pronta para imprimir: tamanho em pontos + lista de elementos.
// Qualquer modo (validade, texto livre...) vira um LayoutEtiqueta.
struct LayoutEtiqueta
{
    int largura = 560;      // pontos (8 = 1 mm)
    int altura = 400;
    int copias = 1;
    QList<ElementoEtiqueta> elementos;
};

// Dados de uma etiqueta de validade.
struct EtiquetaValidade
{
    enum class Armazenamento { Resfriado, Congelado, Ambiente };

    QString produto;
    Armazenamento armazenamento = Armazenamento::Resfriado;
    QString temperatura;              // vazio = usa o padrão do armazenamento
    QDate manipulacao = QDate::currentDate();
    int diasValidade = -1;            // -1 = usa o padrão do armazenamento
    std::optional<QDate> validadeManual; // se preenchido, ignora diasValidade
    QString lote;                     // opcional
    QString responsavel;
    QString empresa;                  // opcional, sai pequeno no rodapé
    int copias = 1;

    // Padrões sugeridos (ajuste conforme o manual de boas práticas)
    static QString temperaturaPadrao(Armazenamento a);
    static int diasPadrao(Armazenamento a);
    static QString nomeArmazenamento(Armazenamento a);

    QString textoTemperatura() const;
    QDate validade() const;
    QString cabecalho() const; // ex.: "CONGELADO  -18 °C"

    // Tamanho da etiqueta em mm (padrão 70 x 50). Mude aqui para outro tamanho:
    // o layout se ajusta proporcionalmente.
    double larguraMm = 70.0;
    double alturaMm = 50.0;
    void setTamanhoMm(double largura, double altura) { larguraMm = largura; alturaMm = altura; }

    static constexpr int pontosPorMm = 8; // 203 dpi
    int larguraPontos() const { return int(std::lround(larguraMm * pontosPorMm)); }
    int alturaPontos() const { return int(std::lround(alturaMm * pontosPorMm)); }

    // Layout da etiqueta (fonte única para impressão e prévia)
    QList<ElementoEtiqueta> elementos() const;
    LayoutEtiqueta layout() const { return {larguraPontos(), alturaPontos(), copias, elementos()}; }
};

// Modo texto livre: um texto qualquer, com tamanho de letra de 0 a 29
// e quebra automática de linha. "\n" no texto força uma nova linha.
struct EtiquetaTextoLivre
{
    // Tamanho da letra: inteiro de 0 a TamanhoMax (29). 0 = antigo PP (~2,3 mm), 29 = antigo XXXXG (~30 mm),
    // cada nível aumenta a letra ~0,96 mm. Abaixo de 0 vira 0, acima de 29 vira 29.
    static constexpr int TamanhoMin = 0;
    static constexpr int TamanhoMax = 29;   // único lugar para mudar o máximo
    static constexpr int TamanhoPadrao = 2;   // ~4,2 mm, o mais perto da fonte do nome do produto
    enum class Alinhamento { Esquerda, Centro };

    QString texto;                    // espaços no começo da linha são mantidos (centralizar à mão)
    int tamanho = TamanhoPadrao;      // 0 a 29 (valores fora são limitados na hora de gerar)
    void setTamanho(int nivel) { tamanho = limitarTamanho(nivel); }
    Alinhamento alinhamento = Alinhamento::Esquerda;
    bool maiusculas = true;           // converte para maiúsculas, como na etiqueta de validade
    int copias = 1;

    double larguraMm = 70.0;
    double alturaMm = 50.0;
    void setTamanhoMm(double largura, double altura) { larguraMm = largura; alturaMm = altura; }
    int larguraPontos() const { return int(std::lround(larguraMm * EtiquetaValidade::pontosPorMm)); }
    int alturaPontos() const { return int(std::lround(alturaMm * EtiquetaValidade::pontosPorMm)); }

    static int limitarTamanho(int nivel) { return std::clamp(nivel, TamanhoMin, TamanhoMax); }
    // Altura da letra para cada nível, no layout base de 70x50
    // (em outros tamanhos de etiqueta é escalada junto com o resto).
    static double alturaFonteMm(int nivel);   // em mm
    static int alturaFonteBase(int nivel);    // em pontos (8 por mm)

    QList<ElementoEtiqueta> elementos() const;
    LayoutEtiqueta layout() const { return {larguraPontos(), alturaPontos(), copias, elementos()}; }
};

// Gera o código da etiqueta (203 dpi, tamanho vindo da EtiquetaValidade) e envia para a impressora
// por rede (RAW, porta 9100), sem travar a interface.
class ImpressoraEtiquetas : public QObject
{
    Q_OBJECT
public:
    enum class Linguagem { ZPL, PPLB };

    explicit ImpressoraEtiquetas(QObject *parent = nullptr);
    ~ImpressoraEtiquetas() override;

    void setEndereco(const QString &host, quint16 porta = 9100);
    void setLinguagem(Linguagem l) { m_linguagem = l; }
    // true: envia acentos em UTF-8 (^CI28). false: remove acentos.
    // Use false se a impressora imprimir caracteres estranhos.
    void setUsarUtf8(bool v) { m_utf8 = v; }
    // Ajuste fino de posição, em PONTOS (8 pontos = 1 mm). Aceita valores negativos.
    //   y negativo = sobe o desenho; y positivo = desce.
    //   x negativo = vai para a esquerda; x positivo = vai para a direita.
    void setAjustePontos(int x, int y) { m_ajusteX = x; m_ajusteY = y; }
    void setAjusteMm(double x, double y)
    { setAjustePontos(int(std::lround(x * 8)), int(std::lround(y * 8))); }
    // Espaço entre as etiquetas (gap) em mm. Padrão 3 mm.
    void setGapMm(double mm) { m_gapMm = mm; }

    // Faz a impressora medir as etiquetas (sensor de gap). Avança algumas etiquetas.
    void calibrar();
    void setTimeoutMs(int ms) { m_timer.setInterval(ms); }

    bool ocupada() const { return m_enviando || !m_fila.isEmpty(); }

    // Coloca a etiqueta na fila e envia. Resultado vem pelos sinais.
    // IMPORTANTE: o objeto precisa continuar existindo até o sinal chegar
    // (deixe como membro da janela, não como variável local no slot).
    void imprimir(const LayoutEtiqueta &l);
    void imprimir(const EtiquetaValidade &e) { imprimir(e.layout()); }
    void imprimir(const EtiquetaTextoLivre &t) { imprimir(t.layout()); }

    // Envia e ESPERA terminar (trava a tela por até alguns segundos).
    // Útil para teste ou se preferir algo simples. Retorna false e preenche mensagemErro se falhar.
    bool imprimirAgora(const LayoutEtiqueta &l, QString *mensagemErro = nullptr);
    bool imprimirAgora(const EtiquetaValidade &e, QString *mensagemErro = nullptr)
    { return imprimirAgora(e.layout(), mensagemErro); }
    bool imprimirAgora(const EtiquetaTextoLivre &t, QString *mensagemErro = nullptr)
    { return imprimirAgora(t.layout(), mensagemErro); }

    // Envia bytes quaisquer para host:porta e espera terminar (usado no teste)
    static bool enviarBruto(const QString &host, quint16 porta, const QByteArray &dados,
                            QString *mensagemErro = nullptr, int timeoutMs = 5000);

    // Só gera o código (útil para salvar em arquivo ou testar)
    QByteArray gerarZpl(const LayoutEtiqueta &l) const;
    QByteArray gerarPplb(const LayoutEtiqueta &l) const;
    QByteArray gerar(const LayoutEtiqueta &l) const;
    QByteArray gerar(const EtiquetaValidade &e) const { return gerar(e.layout()); }
    QByteArray gerar(const EtiquetaTextoLivre &t) const { return gerar(t.layout()); }

    static QString semAcentos(const QString &s);
    // No PPLB as letras têm largura fixa: largura (em pontos) de cada caractere
    // para uma altura de fonte. Usado pela prévia para quebrar as linhas igual à impressora.
    static int larguraCaracterePplb(int alturaFonte);

    // Quebra de linha usada pelo PPLB e pela prévia (mesmo resultado nos dois):
    // por palavras, "\n" força nova linha, espaços no começo de cada linha são mantidos.
    // 'cabe' diz se um trecho cabe na linha. maxChars > 0: palavra maior que a linha é cortada.
    static QStringList quebrarLinhas(const QString &texto, const std::function<bool(const QString &)> &cabe,
                                     int maxLinhas, int maxChars = 0);

signals:
    void impressaoEnviada();          // uma etiqueta (com suas cópias) foi entregue
    void erro(const QString &mensagem);
    void log(const QString &mensagem);   // cada etapa do envio (também vai para o qInfo)

private:
    void enviarProxima();
    void falhar(const QString &msg);
    void concluir();
    void registrar(const QString &msg);

    QTcpSocket m_socket;
    QTimer m_timer;
    QQueue<QByteArray> m_fila;
    QByteArray m_atual;
    bool m_enviando = false;
    qint64 m_enviados = 0;
    quint64 m_job = 0;
    int m_esperaAntesDeFechar = 300; // ms
    QString m_host;
    quint16 m_porta = 9100;
    Linguagem m_linguagem = Linguagem::ZPL;
    bool m_utf8 = true;
    int m_ajusteX = 0, m_ajusteY = 0;  // em pontos
    double m_gapMm = 3.0;

    QList<ElementoEtiqueta> elementosAjustados(const LayoutEtiqueta &e) const;
};
