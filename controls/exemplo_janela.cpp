// Exemplo com janela: escolha do modo (validade ou texto livre), formulário,
// pré-visualização em tempo real (PreviaEtiqueta dentro da janela) e impressão.
// Uso: exemplo_janela                                   (abre a janela)
//      exemplo_janela --png base.png [--tamanho 50x30]  (salva base-validade.png e base-texto.png)
#include "etiquetavalidade.h"
#include "previaetiqueta.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

class JanelaEtiqueta : public QWidget
{
public:
    JanelaEtiqueta()
    {
        setWindowTitle("Etiquetas");
        using A = EtiquetaValidade::Armazenamento;
        QSettings cfg;

        // ---- Comum aos dois modos ----
        modo = new QComboBox;
        modo->addItem("Etiqueta de validade");
        modo->addItem("Texto livre");
        largura = new QDoubleSpinBox; largura->setRange(20, 104); largura->setSuffix(" mm");
        altura = new QDoubleSpinBox; altura->setRange(15, 200); altura->setSuffix(" mm");
        largura->setValue(cfg.value("etiqueta/largura", 70.0).toDouble());
        altura->setValue(cfg.value("etiqueta/altura", 50.0).toDouble());
        copias = new QSpinBox; copias->setRange(1, 500);
        linguagem = new QComboBox;
        linguagem->addItem("ZPL");
        linguagem->addItem("PPLB");
        linguagem->setCurrentIndex(cfg.value("impressora/linguagem", 1).toInt());
        ip = new QLineEdit(cfg.value("impressora/ip", "192.168.0.252").toString());

        auto *comum = new QFormLayout;
        comum->addRow("Modo", modo);
        comum->addRow("Largura", largura);
        comum->addRow("Altura", altura);

        // ---- Página 1: validade ----
        produto = new QLineEdit("Frango desfiado");
        armazenamento = new QComboBox;
        armazenamento->addItem("Resfriado", int(A::Resfriado));
        armazenamento->addItem("Congelado", int(A::Congelado));
        armazenamento->addItem("Ambiente", int(A::Ambiente));
        temperatura = new QLineEdit(EtiquetaValidade::temperaturaPadrao(A::Resfriado));
        manipulacao = new QDateEdit(QDate::currentDate());
        manipulacao->setCalendarPopup(true);
        manipulacao->setDisplayFormat("dd/MM/yyyy");
        dias = new QSpinBox; dias->setRange(0, 999); dias->setValue(EtiquetaValidade::diasPadrao(A::Resfriado));
        validade = new QDateEdit; validade->setCalendarPopup(true);
        validade->setDisplayFormat("dd/MM/yyyy");
        lote = new QLineEdit;
        responsavel = new QLineEdit;
        empresa = new QLineEdit(cfg.value("etiqueta/empresa").toString());

        auto *pagValidade = new QWidget;
        auto *fv = new QFormLayout(pagValidade);
        fv->setContentsMargins(0, 0, 0, 0);
        fv->addRow("Produto", produto);
        fv->addRow("Armazenamento", armazenamento);
        fv->addRow("Temperatura", temperatura);
        fv->addRow("Manipulação", manipulacao);
        fv->addRow("Validade (dias)", dias);
        fv->addRow("Validade", validade);
        fv->addRow("Lote", lote);
        fv->addRow("Responsável", responsavel);
        fv->addRow("Empresa", empresa);

        // ---- Página 2: texto livre ----
        texto = new QPlainTextEdit;
        texto->setPlaceholderText("Digite o texto. Enter cria uma nova linha; o resto quebra sozinho.");
        tamanhoTexto = new QComboBox;
        for (int k = 0; k <= int(EtiquetaTextoLivre::Tamanho::Gigante); ++k)
            tamanhoTexto->addItem(EtiquetaTextoLivre::nomeTamanho(EtiquetaTextoLivre::Tamanho(k)), k);
        tamanhoTexto->setCurrentIndex(int(EtiquetaTextoLivre::Tamanho::Medio));
        maiusculas = new QCheckBox("Imprimir em maiúsculas");
        maiusculas->setChecked(true);
        auto *pagTexto = new QWidget;
        auto *ft = new QVBoxLayout(pagTexto);
        ft->setContentsMargins(0, 0, 0, 0);
        auto *linhaTam = new QFormLayout;
        linhaTam->addRow("Tamanho da letra", tamanhoTexto);
        ft->addLayout(linhaTam);
        ft->addWidget(texto, 1);
        ft->addWidget(maiusculas);

        paginas = new QStackedWidget;
        paginas->addWidget(pagValidade);
        paginas->addWidget(pagTexto);

        auto *rodape = new QFormLayout;
        rodape->addRow("Cópias", copias);
        rodape->addRow("IP da impressora", ip);
        rodape->addRow("Linguagem", linguagem);

        auto *imprimir = new QPushButton("Imprimir");
        status = new QLabel;

        auto *esquerda = new QVBoxLayout;
        esquerda->addLayout(comum);
        esquerda->addWidget(paginas, 1);
        esquerda->addLayout(rodape);
        esquerda->addWidget(imprimir);
        esquerda->addWidget(status);

        // ---- Prévia dentro da janela ----
        previa = new PreviaEtiqueta;

        auto *layout = new QHBoxLayout(this);
        layout->addLayout(esquerda, 2);
        layout->addWidget(previa, 3);

        // ---- Ligações ----
        auto aplicaLinguagem = [this] {
            const auto l = linguagem->currentIndex() == 1 ? ImpressoraEtiquetas::Linguagem::PPLB
                                                          : ImpressoraEtiquetas::Linguagem::ZPL;
            impressora.setLinguagem(l);
            previa->setLinguagem(l);
        };
        connect(linguagem, &QComboBox::currentIndexChanged, this, aplicaLinguagem);
        aplicaLinguagem();
        connect(modo, &QComboBox::currentIndexChanged, this, [this](int i) {
            paginas->setCurrentIndex(i);
            previa->setModo(i == 0 ? PreviaEtiqueta::Modo::Validade : PreviaEtiqueta::Modo::TextoLivre);
        });
        connect(armazenamento, &QComboBox::currentIndexChanged, this, [this] {
            const auto a = A(armazenamento->currentData().toInt());
            temperatura->setText(EtiquetaValidade::temperaturaPadrao(a));
            dias->setValue(EtiquetaValidade::diasPadrao(a));
        });
        auto recalcula = [this] {
            QSignalBlocker b(validade);
            validade->setDate(manipulacao->date().addDays(dias->value()));
            atualizar();
        };
        connect(manipulacao, &QDateEdit::dateChanged, this, recalcula);
        connect(dias, &QSpinBox::valueChanged, this, recalcula);
        connect(validade, &QDateEdit::dateChanged, this, [this] {
            QSignalBlocker b(dias);
            dias->setValue(std::max<qint64>(0, manipulacao->date().daysTo(validade->date())));
            atualizar();
        });
        for (QLineEdit *le : {produto, temperatura, lote, responsavel, empresa})
            connect(le, &QLineEdit::textChanged, this, &JanelaEtiqueta::atualizar);
        connect(texto, &QPlainTextEdit::textChanged, this, &JanelaEtiqueta::atualizar);
        connect(maiusculas, &QCheckBox::toggled, this, &JanelaEtiqueta::atualizar);
        connect(tamanhoTexto, &QComboBox::currentIndexChanged, this, &JanelaEtiqueta::atualizar);
        connect(largura, &QDoubleSpinBox::valueChanged, this, &JanelaEtiqueta::atualizar);
        connect(altura, &QDoubleSpinBox::valueChanged, this, &JanelaEtiqueta::atualizar);
        connect(copias, &QSpinBox::valueChanged, this, &JanelaEtiqueta::atualizar);

        // Imprime exatamente o que a prévia mostra
        connect(imprimir, &QPushButton::clicked, this, [this] {
            QSettings cfg;
            cfg.setValue("impressora/ip", ip->text().trimmed());
            cfg.setValue("etiqueta/empresa", empresa->text().trimmed());
            cfg.setValue("etiqueta/largura", largura->value());
            cfg.setValue("etiqueta/altura", altura->value());
            cfg.setValue("impressora/linguagem", linguagem->currentIndex());
            impressora.setEndereco(ip->text().trimmed(), 9100);
            status->setText("Enviando...");
            impressora.imprimir(previa->layoutAtual());
        });
        connect(&impressora, &ImpressoraEtiquetas::impressaoEnviada, this, [this] { status->setText("Etiqueta enviada."); });
        connect(&impressora, &ImpressoraEtiquetas::erro, this, [this](const QString &m) { status->setText(m); });

        recalcula();
        resize(1100, 560);
    }

    EtiquetaValidade dadosValidade() const
    {
        EtiquetaValidade e;
        e.setTamanhoMm(largura->value(), altura->value());
        e.produto = produto->text();
        e.armazenamento = EtiquetaValidade::Armazenamento(armazenamento->currentData().toInt());
        e.temperatura = temperatura->text();
        e.manipulacao = manipulacao->date();
        e.diasValidade = dias->value();
        e.lote = lote->text();
        e.responsavel = responsavel->text();
        e.empresa = empresa->text();
        e.copias = copias->value();
        return e;
    }

    EtiquetaTextoLivre dadosTexto() const
    {
        EtiquetaTextoLivre t;
        t.setTamanhoMm(largura->value(), altura->value());
        t.texto = texto->toPlainText();
        t.maiusculas = maiusculas->isChecked();
        t.tamanho = EtiquetaTextoLivre::Tamanho(tamanhoTexto->currentData().toInt());
        t.copias = copias->value();
        return t;
    }

    // Atualiza os dados dos dois modos; a prévia mostra o modo escolhido
    void atualizar()
    {
        previa->setEtiqueta(dadosValidade());
        previa->setTextoLivre(dadosTexto());
    }

    QComboBox *modo, *armazenamento, *linguagem, *tamanhoTexto;
    QStackedWidget *paginas;
    QLineEdit *produto, *temperatura, *lote, *responsavel, *empresa, *ip;
    QPlainTextEdit *texto;
    QCheckBox *maiusculas;
    QDateEdit *manipulacao, *validade;
    QSpinBox *dias, *copias;
    QDoubleSpinBox *largura, *altura;
    QLabel *status;
    PreviaEtiqueta *previa;
    ImpressoraEtiquetas impressora;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Etiquetas");
    QApplication::setApplicationName("EtiquetaValidade");

    JanelaEtiqueta janela;
    const QStringList args = app.arguments();
    const int i = args.indexOf("--png");
    if (i >= 0 && i + 1 < args.size()) {
        janela.armazenamento->setCurrentIndex(1);
        janela.lote->setText("L-1210");
        janela.responsavel->setText("Joao Felipe da Silva");
        janela.empresa->setText("Nome da empresa");
        janela.texto->setPlainText("Atenção: produto para uso interno da cozinha. "
                                   "Manter fechado e identificado após aberto.\nNão recongelar.");
        const int t = args.indexOf("--tamanho");      // ex.: --tamanho 50x30
        if (t >= 0 && t + 1 < args.size()) {
            const QStringList lxa = args[t + 1].split('x');
            janela.largura->setValue(lxa.value(0).toDouble());
            janela.altura->setValue(lxa.value(1).toDouble());
        }
        QString base = args[i + 1];
        base.chop(4);
        janela.show();
        janela.grab().save(base + "-validade.png");
        janela.modo->setCurrentIndex(1);
        janela.grab().save(base + "-texto.png");
        // Uma imagem de cada tamanho de letra (só a prévia)
        janela.texto->setPlainText("Uso interno. Manter refrigerado.");
        for (int k = 0; k < janela.tamanhoTexto->count(); ++k) {
            janela.tamanhoTexto->setCurrentIndex(k);
            janela.previa->grab().save(base + QString("-tam%1.png").arg(k));
        }
        return 0;
    }
    janela.show();
    return app.exec();
}
