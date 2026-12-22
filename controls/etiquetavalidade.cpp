#include "etiquetavalidade.h"

#include <QDebug>
#include <QStringList>
#include <algorithm>
#include <cmath>

namespace {
constexpr int DOTS_MM = EtiquetaValidade::pontosPorMm;
// Layout BASE desenhado para 70 x 50 mm (560 x 400 pontos).
// Para outros tamanhos, elementos() escala tudo proporcionalmente.
constexpr int W = 560, H = 400, M = 16, LARG = W - 2 * M;

// Posições (em pontos). TOPO = margem de cima, para não imprimir no limite da etiqueta.
constexpr int TOPO = 16;                                   // 2 mm
constexpr int BAR_Y = TOPO, BAR_H = 60, CAB_Y = TOPO + 10, CAB_H = 40;
constexpr int PROD_Y = 86, PROD_H = 34;
constexpr int LINHA1 = 164, LINHA2 = 274;
constexpr int MAN_LBL_Y = 180, MAN_LBL_H = 24, MAN_Y = 172, MAN_H = 34;
constexpr int VAL_LBL_Y = 224, VAL_LBL_H = 28, VAL_Y = 212, VAL_H = 54;
constexpr int VAL_X = 200;
constexpr int LOTE_Y = 288, RESP_Y = 318, PEQ_H = 24;      // lote e, abaixo, o responsável
constexpr int EMPRESA_Y = 354, EMPRESA_H = 22;             // nome da empresa, centralizado

QString dataCurta(const QDate &d) { return d.isValid() ? d.toString("dd/MM/yy") : QString(); }

// Fontes internas PPLB/EPL2 (largura, altura em pontos): escolhe a mais próxima da altura pedida
struct Fonte { int n, w, h; };
const Fonte fontesPplb[] = {{1, 8, 12}, {2, 10, 16}, {3, 12, 20}, {4, 14, 24}};
struct Escolha { int n, multH, multV, larguraChar; };
Escolha escolher(int altura)
{
    Escolha best{4, 1, 1, 16};
    int erroMin = 1 << 30;
    // Fonte 5 (32x48, só maiúsculas e números) apenas para letras enormes (XXXXG)
    static const Fonte fonte5{5, 32, 48};
    QList<Fonte> fontes(std::begin(fontesPplb), std::end(fontesPplb));
    if (altura >= 200) fontes << fonte5;
    for (const auto &f : fontes)
        for (int v = 1; v <= 9; ++v) {     // EPL: ampliação vertical 1 a 9, horizontal 1 a 6
            const int h = std::min(v, 6);
            // prefere fonte maior com menos ampliação (fica menos "quadriculada")
            // ampliação desigual (v > h) deixa a letra estreita: só quando não há outro jeito (XXXG)
            int erro = std::abs(f.h * v - altura) + 3 * (v - 1) + (v > h ? 20 : 0);
            if (erro < erroMin) { erroMin = erro; best = {f.n, h, v, (f.w + 2) * h}; }
        }
    return best;
}

// Escala o layout base (70x50 = W x H) para o tamanho real da etiqueta
void escalar(QList<ElementoEtiqueta> &l, int largura, int altura)
{
    const double sx = double(largura) / W;   // largura
    const double sy = double(altura) / H;    // altura
    const double sf = std::min(sx, sy);      // letras: usa a menor escala para caber
    if (std::abs(sx - 1.0) < 1e-6 && std::abs(sy - 1.0) < 1e-6) return;
    auto r = [](double v) { return int(std::lround(v)); };
    for (auto &el : l) {
        el.x = r(el.x * sx);
        el.y = r(el.y * sy);
        el.largura = r(el.largura * sx);
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa)
            el.altura = std::max(2, r(el.altura * sy));   // linhas nunca menores que 2 pontos
        else
            el.altura = std::max(12, r(el.altura * sf));  // letra mínima legível
    }
}
}

// ---------------- EtiquetaValidade ----------------

QString EtiquetaValidade::temperaturaPadrao(Armazenamento a)
{
    switch (a) {
    case Armazenamento::Resfriado: return QStringLiteral("0 a 5 °C");
    case Armazenamento::Congelado: return QStringLiteral("-18 °C");
    default: return {};
    }
}

int EtiquetaValidade::diasPadrao(Armazenamento a)
{
    switch (a) {
    case Armazenamento::Resfriado: return 3;
    case Armazenamento::Congelado: return 30;
    default: return 1;
    }
}

QString EtiquetaValidade::nomeArmazenamento(Armazenamento a)
{
    switch (a) {
    case Armazenamento::Resfriado: return QStringLiteral("RESFRIADO");
    case Armazenamento::Congelado: return QStringLiteral("CONGELADO");
    default: return QStringLiteral("AMBIENTE");
    }
}

QString EtiquetaValidade::textoTemperatura() const
{
    return temperatura.isEmpty() ? temperaturaPadrao(armazenamento) : temperatura;
}

QDate EtiquetaValidade::validade() const
{
    if (validadeManual) return *validadeManual;
    return manipulacao.addDays(diasValidade >= 0 ? diasValidade : diasPadrao(armazenamento));
}

QString EtiquetaValidade::cabecalho() const
{
    return (nomeArmazenamento(armazenamento) + "  " + textoTemperatura()).trimmed();
}

QList<ElementoEtiqueta> EtiquetaValidade::elementos() const
{
    using T = ElementoEtiqueta::Tipo;
    auto caixa = [](int x, int y, int w, int h) {
        ElementoEtiqueta e; e.tipo = T::Caixa; e.x = x; e.y = y; e.largura = w; e.altura = h; return e;
    };
    auto texto = [](int x, int y, int h, const QString &s) {
        ElementoEtiqueta e; e.x = x; e.y = y; e.altura = h; e.texto = s; return e;
    };

    QList<ElementoEtiqueta> l;
    // Faixa preta com armazenamento e temperatura (texto em branco)
    l << caixa(0, BAR_Y, W, BAR_H);
    auto cab = texto(0, CAB_Y, CAB_H, cabecalho());
    cab.largura = W; cab.centralizado = true; cab.reverso = true;
    l << cab;
    // Produto (até 2 linhas)
    auto prod = texto(M, PROD_Y, PROD_H, produto.toUpper());
    prod.largura = LARG; prod.linhas = 2;
    l << prod;
    l << caixa(M, LINHA1, LARG, 2);
    // Datas
    l << texto(M, MAN_LBL_Y, MAN_LBL_H, QStringLiteral("MANIP.:"));
    l << texto(VAL_X, MAN_Y, MAN_H, dataCurta(manipulacao));
    l << texto(M, VAL_LBL_Y, VAL_LBL_H, QStringLiteral("VALIDADE:"));
    l << texto(VAL_X, VAL_Y, VAL_H, dataCurta(validade()));
    l << caixa(M, LINHA2, LARG, 2);
    // Lote e responsável
    l << texto(M, LOTE_Y, PEQ_H, QStringLiteral("LOTE: ") + lote.toUpper());
    l << texto(M, RESP_Y, PEQ_H, QStringLiteral("RESP.: ") + responsavel.toUpper());
    // Nome da empresa (opcional)
    if (!empresa.trimmed().isEmpty()) {
        auto emp = texto(0, EMPRESA_Y, EMPRESA_H, empresa.trimmed().toUpper());
        emp.largura = W; emp.centralizado = true;
        l << emp;
    }

    escalar(l, larguraPontos(), alturaPontos());
    return l;
}

// ---------------- EtiquetaTextoLivre ----------------

int EtiquetaTextoLivre::alturaFonteBase(Tamanho t)
{
    // Em pontos (8 = 1 mm), para etiqueta 70x50. M = PROD_H (nome do produto).
    switch (t) {
    case Tamanho::PP:   return 18;      // ~2,3 mm
    case Tamanho::P:    return 24;      // ~3 mm
    case Tamanho::M:    return PROD_H;  // 34 (~4,3 mm)
    case Tamanho::G:    return 48;      // ~6 mm
    case Tamanho::GG:   return 64;      // ~8 mm
    case Tamanho::XG:   return 80;      // ~10 mm
    case Tamanho::XXG:  return 140;     // ~17,5 mm: 2 linhas em 70x50
    case Tamanho::XXXG: return 190;     // ~24 mm: 1 linha em 70x50
    case Tamanho::XXXXG: return 240;    // ~30 mm: 1 linha e 3 letras por linha em 70x50 (PPLB)
    }
    return PROD_H;
}

QString EtiquetaTextoLivre::nomeTamanho(Tamanho t)
{
    static const char *nomes[] = {"PP", "P", "M", "G", "GG", "XG", "XXG", "XXXG", "XXXXG"};
    return QString::fromLatin1(nomes[std::clamp(int(t), 0, 8)]);
}

QList<ElementoEtiqueta> EtiquetaTextoLivre::elementos() const
{
    // Letra do tamanho escolhido (base 70x50), escalada para o tamanho da etiqueta.
    const int w = larguraPontos(), h = alturaPontos();
    const double sx = double(w) / W, sy = double(h) / H, sf = std::min(sx, sy);
    ElementoEtiqueta el;
    el.altura = std::max(12, int(std::lround(alturaFonteBase(tamanho) * sf)));
    el.x = int(std::lround(M * sx));
    el.y = int(std::lround(TOPO * sy));
    el.largura = w - 2 * el.x;
    // Quantas linhas cabem (cada linha = altura da fonte + 2 pontos)
    el.linhas = std::max(1, (h - 2 * el.y) / (el.altura + 2));
    el.texto = maiusculas ? texto.toUpper() : texto;
    el.centralizado = (alinhamento == Alinhamento::Centro);
    el.texto.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    return {el};
}

// ---------------- ImpressoraEtiquetas ----------------

ImpressoraEtiquetas::ImpressoraEtiquetas(QObject *parent) : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(8000);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        falhar(tr("Tempo esgotado falando com a impressora %1:%2 (estado: %3)")
                   .arg(m_host).arg(m_porta).arg(int(m_socket.state())));
    });

    connect(&m_socket, &QTcpSocket::stateChanged, this, [this](QAbstractSocket::SocketState st) {
        static const char *nomes[] = {"desconectado", "buscando endereço", "conectando",
                                      "conectado", "bound", "listening", "fechando"};
        registrar(QStringLiteral("estado do socket: %1").arg(nomes[std::clamp(int(st), 0, 6)]));
    });

    // 1) Só escreve DEPOIS de conectado
    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        registrar(QStringLiteral("conectado em %1:%2, enviando %3 bytes")
                      .arg(m_host).arg(m_porta).arg(m_atual.size()));
        m_enviados = 0;
        const qint64 n = m_socket.write(m_atual);   // <<< AQUI é o write
        if (n != m_atual.size()) {
            falhar(tr("write() aceitou só %1 de %2 bytes: %3").arg(n).arg(m_atual.size()).arg(m_socket.errorString()));
            return;
        }
        m_socket.flush();                            // empurra os dados para a rede já
    });

    // 2) Espera TODOS os bytes saírem antes de fechar
    connect(&m_socket, &QTcpSocket::bytesWritten, this, [this](qint64 n) {
        m_enviados += n;
        registrar(QStringLiteral("bytes enviados: %1 de %2").arg(m_enviados).arg(m_atual.size()));
        if (m_socket.bytesToWrite() == 0 && m_enviados >= m_atual.size()) {
            // Dá um tempo para a impressora ler antes de fechar a conexão
            const quint64 job = m_job;
            QTimer::singleShot(m_esperaAntesDeFechar, this, [this, job] {
                if (!m_enviando || job != m_job) return;
                registrar(QStringLiteral("tudo enviado, fechando a conexão"));
                m_socket.disconnectFromHost();   // o sinal disconnected conclui o envio
                // Se a impressora não fechar em 2 s, fecha à força (os dados já foram)
                QTimer::singleShot(2000, this, [this, job] {
                    if (m_enviando && job == m_job) { m_socket.abort(); concluir(); }
                });
            });
        }
    });

    connect(&m_socket, &QTcpSocket::disconnected, this, [this] {
        registrar(QStringLiteral("desconectado"));
        // Impressora fechou depois de receber tudo: sucesso
        if (m_enviando && m_enviados >= m_atual.size()) concluir();
    });

    connect(&m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError e) {
        registrar(QStringLiteral("erro do socket (%1): %2").arg(int(e)).arg(m_socket.errorString()));
        // Algumas impressoras fecham a conexão sozinhas depois de receber: não é erro.
        if (e == QAbstractSocket::RemoteHostClosedError && m_enviados >= m_atual.size()) return;
        falhar(tr("Erro na impressora %1:%2 - %3").arg(m_host).arg(m_porta).arg(m_socket.errorString()));
    });
}

ImpressoraEtiquetas::~ImpressoraEtiquetas()
{
    // Causa comum de "não imprime nada": o objeto é destruído antes de terminar o envio
    // (ex.: criado como variável local dentro de um slot). Mantenha-o como membro da janela.
    if (ocupada())
        qWarning() << "ImpressoraEtiquetas destruída antes de terminar o envio! Nada foi impresso.";

    // Evita crash ao fechar o programa: desliga os sinais do socket e do timer ANTES
    // de eles serem destruídos. Sem isso, o destrutor do QTcpSocket emite
    // "disconnected"/"stateChanged" e chama os slots deste objeto já pela metade
    // (e o m_timer, que é destruído antes do m_socket).
    m_enviando = false;
    m_fila.clear();
    disconnect(&m_socket, nullptr, this, nullptr);
    disconnect(&m_timer, nullptr, this, nullptr);
    m_timer.stop();
    m_socket.abort();
}

void ImpressoraEtiquetas::registrar(const QString &msg)
{
    qInfo().noquote() << "[Impressora]" << msg;
    emit log(msg);
}

void ImpressoraEtiquetas::setEndereco(const QString &host, quint16 porta)
{
    m_host = host.trimmed();
    m_porta = porta;
}

void ImpressoraEtiquetas::imprimir(const LayoutEtiqueta &e)
{
    if (m_host.isEmpty()) {
        // Avisa de forma assíncrona, igual aos outros erros
        QTimer::singleShot(0, this, [this] { emit erro(tr("Configure o IP da impressora antes de imprimir.")); });
        return;
    }
    m_fila.enqueue(gerar(e));
    registrar(QStringLiteral("etiqueta na fila (%1 na fila)").arg(m_fila.size()));
    if (!m_enviando) enviarProxima();
}

void ImpressoraEtiquetas::enviarProxima()
{
    if (m_fila.isEmpty()) return;
    m_atual = m_fila.dequeue();
    m_enviados = 0;
    m_socket.abort();          // limpa conexão antiga ANTES de marcar o envio novo
    ++m_job;
    m_enviando = true;
    m_timer.start();
    registrar(QStringLiteral("conectando em %1:%2...").arg(m_host).arg(m_porta));
    m_socket.connectToHost(m_host, m_porta);
}

void ImpressoraEtiquetas::concluir()
{
    if (!m_enviando) return;
    m_enviando = false;
    m_timer.stop();
    registrar(QStringLiteral("etiqueta enviada"));
    emit impressaoEnviada();
    enviarProxima();
}

void ImpressoraEtiquetas::falhar(const QString &msg)
{
    if (!m_enviando) return;
    m_enviando = false;
    m_timer.stop();
    m_fila.clear();          // não continua imprimindo depois de um erro
    m_socket.abort();
    registrar(QStringLiteral("FALHA: ") + msg);
    emit erro(msg);
}

// Aplica o ajuste fino: move tudo e corta o que sair da etiqueta
QList<ElementoEtiqueta> ImpressoraEtiquetas::elementosAjustados(const LayoutEtiqueta &e) const
{
    const int W = e.largura, H = e.altura;
    QList<ElementoEtiqueta> out;
    for (ElementoEtiqueta el : e.elementos) {
        el.x += m_ajusteX;
        el.y += m_ajusteY;
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa) {
            // Caixa que passa da borda é encurtada (ex.: faixa preta do topo ao subir)
            if (el.x < 0) { el.largura += el.x; el.x = 0; }
            if (el.y < 0) { el.altura += el.y; el.y = 0; }
            el.largura = std::min(el.largura, W - el.x);
            el.altura = std::min(el.altura, H - el.y);
            if (el.largura <= 0 || el.altura <= 0) continue;
        } else {
            el.x = std::max(0, el.x);
            el.y = std::max(0, el.y);
            if (el.y >= H) continue;
        }
        out << el;
    }
    return out;
}

void ImpressoraEtiquetas::calibrar()
{
    if (m_host.isEmpty()) {
        QTimer::singleShot(0, this, [this] { emit erro(tr("Configure o IP da impressora antes de calibrar.")); });
        return;
    }
    // PPLB/EPL2: "xa" = AutoSense do gap. ZPL: "~JC" = calibrar sensor.
    m_fila.enqueue(m_linguagem == Linguagem::PPLB ? QByteArray("\r\nxa\r\n") : QByteArray("~JC\r\n"));
    registrar(QStringLiteral("calibração na fila"));
    if (!m_enviando) enviarProxima();
}

bool ImpressoraEtiquetas::imprimirAgora(const LayoutEtiqueta &e, QString *mensagemErro)
{
    return enviarBruto(m_host, m_porta, gerar(e), mensagemErro);
}

bool ImpressoraEtiquetas::enviarBruto(const QString &host, quint16 porta, const QByteArray &dados,
                                      QString *mensagemErro, int timeoutMs)
{
    auto erro = [&](const QString &m) {
        qWarning().noquote() << "[Impressora]" << m;
        if (mensagemErro) *mensagemErro = m;
        return false;
    };
    QTcpSocket s;
    qInfo().noquote() << "[Impressora] conectando em" << host << porta;
    s.connectToHost(host, porta);
    if (!s.waitForConnected(timeoutMs))
        return erro(QStringLiteral("não conectou em %1:%2 - %3").arg(host).arg(porta).arg(s.errorString()));
    qInfo().noquote() << "[Impressora] conectado, enviando" << dados.size() << "bytes";
    if (s.write(dados) != dados.size())
        return erro(QStringLiteral("write falhou: ") + s.errorString());
    s.flush();
    while (s.bytesToWrite() > 0)
        if (!s.waitForBytesWritten(timeoutMs))
            return erro(QStringLiteral("envio não terminou: ") + s.errorString());
    qInfo().noquote() << "[Impressora] tudo enviado, fechando";
    s.waitForReadyRead(300);           // pequena pausa para a impressora ler
    s.disconnectFromHost();
    if (s.state() != QAbstractSocket::UnconnectedState) s.waitForDisconnected(2000);
    qInfo().noquote() << "[Impressora] ok";
    return true;
}

QStringList ImpressoraEtiquetas::quebrarLinhas(const QString &texto,
                                               const std::function<bool(const QString &)> &cabe,
                                               int maxLinhas, int maxChars)
{
    QStringList linhas;
    for (const QString &paragrafo : texto.split('\n')) {
        // Espaços no começo da linha viram recuo (para centralizar à mão)
        int n = 0;
        while (n < paragrafo.size() && paragrafo.at(n) == ' ') ++n;
        QString atual(n, ' ');
        auto vazia = [&] { return atual.trimmed().isEmpty(); };
        for (QString w : paragrafo.mid(n).split(' ', Qt::SkipEmptyParts)) {
            while (maxChars > 0 && w.size() > maxChars) {   // palavra maior que a linha: corta
                if (!vazia()) linhas << atual;
                atual.clear();
                linhas << w.left(maxChars);
                w = w.mid(maxChars);
            }
            const QString t = vazia() ? atual + w : atual + ' ' + w;
            if (cabe(t)) atual = t;
            else if (vazia()) atual = w;                     // recuo + palavra não cabem: tira o recuo
            else { linhas << atual; atual = w; }
        }
        linhas << (vazia() ? QString() : atual);             // linha vazia continua ocupando espaço
    }
    // Tira linhas vazias que sobram no fim (a não ser que o texto termine com Enter)
    while (linhas.size() > 1 && linhas.last().isEmpty() && !texto.endsWith('\n')) linhas.removeLast();
    return linhas.mid(0, maxLinhas);
}

int ImpressoraEtiquetas::larguraCaracterePplb(int alturaFonte)
{
    return escolher(alturaFonte).larguraChar;
}

QString ImpressoraEtiquetas::semAcentos(const QString &s)
{
    QString d = s.normalized(QString::NormalizationForm_D), out;
    for (QChar c : d) {
        if (c.category() == QChar::Mark_NonSpacing) continue;
        if (c == QChar(0x00B0)) continue;            // °
        if (c.unicode() < 0x20 || c.unicode() > 0x7E) continue;
        out += c;
    }
    return out;
}

QByteArray ImpressoraEtiquetas::gerar(const LayoutEtiqueta &e) const
{
    return m_linguagem == Linguagem::ZPL ? gerarZpl(e) : gerarPplb(e);
}

QByteArray ImpressoraEtiquetas::gerarZpl(const LayoutEtiqueta &e) const
{
    // Texto seguro para ZPL: ^ e ~ são comandos
    auto t = [this](QString s) {
        if (!m_utf8) s = semAcentos(s);
        s.replace('^', ' ').replace('~', ' ');
        s.replace('\r', ' ');
        s.replace('\n', QStringLiteral("\\&"));   // \& = nova linha dentro do ^FB
        return s;
    };

    QString z = QStringLiteral("^XA\n");
    if (m_utf8) z += "^CI28\n";
    z += "^MTT\n";                                       // transferência térmica (ribbon)
    z += QString("^PW%1\n^LL%2\n^LH0,0\n^LT0\n").arg(e.largura).arg(e.altura);

    for (const auto &el : elementosAjustados(e)) {
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa) {
            z += QString("^FO%1,%2^GB%3,%4,%5^FS\n").arg(el.x).arg(el.y).arg(el.largura).arg(el.altura)
                     .arg(std::min(el.largura, el.altura));
            continue;
        }
        z += QString("^FO%1,%2^A0N,%3,%3").arg(el.x).arg(el.y).arg(el.altura);
        if (el.largura > 0)
            z += QString("^FB%1,%2,%3,%4").arg(el.largura).arg(el.linhas)
                     .arg(el.linhas > 1 ? 2 : 0).arg(el.centralizado ? "C" : "L");
        if (el.reverso) z += "^FR";
        z += "^FD" + t(el.texto) + "^FS\n";
    }
    z += QString("^PQ%1\n^XZ\n").arg(std::max(1, e.copias));
    z.replace("\n", "\r\n");                             // fim de linha CRLF
    return m_utf8 ? z.toUtf8() : z.toLatin1();
}

QByteArray ImpressoraEtiquetas::gerarPplb(const LayoutEtiqueta &e) const
{

    // q = largura, Q = altura,gap (em pontos), R = ponto de referência, ZT = imprime do topo
    const int gap = int(std::lround(m_gapMm * DOTS_MM));
    QString p = QString("\nN\nq%1\nQ%2,%3\nR0,0\nZT\nD10\nS3\n").arg(e.largura).arg(e.altura).arg(gap);

    for (const auto &el : elementosAjustados(e)) {
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa) {
            p += QString("LO%1,%2,%3,%4\n").arg(el.x).arg(el.y).arg(el.largura).arg(el.altura);
            continue;
        }
        const Escolha f = escolher(el.altura);
        // Sem acentos (por parágrafo, para manter os "\n") e sem aspas
        QStringList partes = el.texto.split('\n');
        for (QString &x : partes) { x = semAcentos(x); x.replace('"', '\''); }
        const QString limpo = partes.join('\n');
        QStringList linhas{QString(limpo).replace('\n', ' ')};
        const int maxChars = el.largura > 0 ? std::max(1, el.largura / f.larguraChar) : 0;
        const bool cabeInteiro = !limpo.contains('\n') && limpo.size() <= maxChars;
        if (el.largura > 0 && !(el.linhas == 1 && cabeInteiro)) {   // quebra manual (PPLB não tem bloco)
            linhas = quebrarLinhas(limpo, [&](const QString &t) { return t.size() <= maxChars; },
                                   el.linhas, maxChars);
        }
        for (int i = 0; i < linhas.size(); ++i) {
            QString linha = linhas[i];
            if (el.centralizado) linha = linha.trimmed();
            if (linha.trimmed().isEmpty()) continue;  // linha em branco: só pula o espaço
            int x = el.x;
            if (el.centralizado && el.largura > 0)
                x = el.x + std::max(0, (el.largura - int(linha.size()) * f.larguraChar) / 2);
            p += QString("A%1,%2,0,%3,%4,%5,%6,\"%7\"\n").arg(x).arg(el.y + i * (el.altura + 2))
                     .arg(f.n).arg(f.multH).arg(f.multV).arg(el.reverso ? "R" : "N").arg(linha);
        }
    }
    p += QString("P%1\n").arg(std::max(1, e.copias));
    p.replace("\n", "\r\n");                             // PPLB/EPL espera CRLF
    return p.toLatin1();
}
