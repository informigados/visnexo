import QtQuick
import QtQuick.Layouts
import "." as Visnexo
import QtQuick.Controls

ColumnLayout {
    id:guide
    required property var host
    property int selectedPage:0
    spacing:10
    readonly property var topics:[
        {page:0,name:"Monitor",title:qsTr("Monitor"),sections:[
            {heading:qsTr("Primeira imagem"),
             body:qsTr("Escolha uma câmera USB ou outro dispositivo de vídeo reconhecido pelo sistema e clique em Iniciar. Para câmeras IP ligadas por cabo Ethernet, com ou sem PoE, ou por Wi-Fi, abra Rede local e escolha um perfil ONVIF autorizado. O computador e a câmera devem estar acessíveis na rede local. Abrir vídeo reproduz um arquivo local. O Monitor usa o canal C1 do Mosaico.")},
            {heading:qsTr("Imagem e movimento"),
             body:qsTr("Compare Original e Processada. Experimente um filtro e ajuste brilho, contraste e limiar. Salvar par exporta as duas imagens. Se houver muitos alertas, reduza a sensibilidade ou limite a região de interesse.")},
            {heading:qsTr("Entender as métricas"),
             body:qsTr("Resolução é a largura e a altura recebidas em pixels. FPS medido é a média de quadros recebidos por segundo no fluxo atual. Quadros lidos é o total decodificado na sessão. Prévia pulada conta quadros substituídos antes de aparecerem na tela. Processamento mede em milissegundos os filtros e a preparação do último quadro. A taxa do fluxo em kb/s vem do leitor de vídeo quando disponível e não mede o tráfego instantâneo da rede.")},
            {heading:qsTr("IA e privacidade"),
             body:qsTr("Em Configurações, escolha modelo, confiança mínima e classes. Ative a IA e revise as sugestões em Marcar. A região de interesse limita a análise. Para ocultar uma área nas próximas imagens, use a máscara de privacidade e confira o resultado.")},
            {heading:qsTr("Efeitos da imagem processada"),
             body:qsTr("A máscara de movimento e o fundo escurecido usam mudanças entre quadros. O fluxo óptico mostra direção por cor e intensidade por brilho. A nitidez realça bordas existentes. A diferença JPEG mostra o efeito da recompressão do quadro e não comprova edição.")+" "+qsTr("Em tela cheia, use a barra superior para alternar entre Original e Processada e escolher um filtro. No Mosaico em tela cheia, amplie um canal para ver os controles dele. A troca vale para o canal exibido.")},
            {heading:qsTr("Visão noturna simulada · verde"),
             body:qsTr("A versão verde simula o fósforo verde, com granulação fina e bordas escurecidas. A versão ciano usa a mesma textura e vinheta com uma paleta azulada. Compare com Original para separar detalhes captados de efeitos visuais.")},
            {heading:qsTr("Realce de sombras"),
             body:qsTr("O realce de sombras clareia áreas escuras que ainda contêm informação e preserva a cor da cena. Os três efeitos dependem da luz que a câmera captou. Eles não detectam calor nem identificam seres vivos por conta própria.")},
            {heading:qsTr("Controles da imagem original"),
             body:qsTr("Em Original, abra Controles para gravar, capturar, mudar a fonte ou ajustar a câmera. Use a roda ou os botões para ampliar a prévia e arraste para mover o enquadramento. Quando o perfil ONVIF anuncia PTZ, o botão PTZ ao lado do zoom abre as setas e o zoom físico. Uma URL de vídeo direta não fornece controle do motor.")+" "+qsTr("O painel de PTZ pode ser arrastado pelo título. Em tela cheia, mova o ponteiro sobre a imagem para mostrar o botão PTZ. A câmera precisa estar aberta com um perfil ONVIF compatível.")+" "+qsTr("Original, Processada e IA usam a roda para ampliar, o arraste para mover a imagem e os botões para preencher ou restaurar. Em IA, alterne o fundo para ver o efeito no mesmo quadro que gerou as marcações. Em PTZ, use Inverter esquerda e direita se a instalação da câmera exigir. A opção fica salva por canal.")}
        ]},
        {page:5,name:"Mosaico",title:qsTr("Mosaico"),sections:[
            {heading:qsTr("Gateway de vídeo"),
             body:qsTr("Para câmeras celulares, abra Fonte, escolha Gateway de vídeo e informe a URL privada do fluxo publicado em RTSP, HTTP ou HTTPS. Uma playlist HLS pode demorar alguns segundos para iniciar. Use o servidor da câmera para ativar e disponibilizar o vídeo JT/T 1078.")+" "+qsTr("Em Identificação da fonte, confira o estado da conexão, o tempo até o primeiro quadro, a idade do último quadro e as tentativas de reconexão. A taxa de transmissão aparece quando informada pelo leitor. Após receber vídeo, salve a fonte para reabri-la pela Central.")},
            {heading:qsTr("Organizar câmeras"),
             body:qsTr("Escolha o tamanho da grade e o primeiro canal. O Mosaico organiza até 32 canais, com até 16 por página. Use as setas, Page Up ou Page Down para navegar. Somente canais ativos reúne as fontes em execução e preenche a grade em ordem. Em tela cheia, o botão Controles alterna os comandos sobre as imagens. Clique duas vezes para isolar um canal e pressione Esc para voltar à grade.")+" "+qsTr("Em cada quadro, abra Fonte para selecionar um dispositivo de vídeo, buscar câmeras ONVIF, abrir um arquivo ou informar uma URL RTSP, HTTP ou HTTPS. Para uma URL manual, use o IP privado do dispositivo ou gravador, sem credenciais, parâmetros ou fragmento. Na Central de câmeras, salve fontes e ajustes e acompanhe CPU, memória e perdas de quadros.")},
            {heading:qsTr("Controles da câmera"),
             body:qsTr("Abra a mira para tirar uma foto, gravar ou iniciar um clipe de 15 s. A prévia SD, HD ou UHD altera apenas a exibição. A resolução da fonte afeta a análise e a gravação. O PTZ depende de suporte ONVIF e fica bloqueado com a máscara ativa.")},
            {heading:qsTr("Câmera ou gravador por endereço"),
             body:qsTr("Em Fonte, selecione Conexão por endereço. Para ONVIF, informe o endereço do serviço, use a conta local do dispositivo e clique em Buscar perfis. Para um perfil RTSP de fabricante, informe o IP privado e a porta. Use o canal do gravador e o fluxo secundário quando disponíveis. A URL de vídeo aceita um endereço fornecido pelo fabricante. Preencha a senha no campo separado. A disponibilidade depende do modelo e do firmware.")},
            {heading:qsTr("Identificação da fonte"),
             body:qsTr("Use Buscar ONVIF para encontrar equipamentos. Se a câmera pedir login, escolha seu endereço em Dispositivos encontrados na rede e informe a conta local. Também é possível informar apenas o IP e a porta ONVIF. Abra Identificação da fonte para ver os dados anunciados pelo equipamento e a resolução recebida. Em Nome do canal, grave um nome como Entrada ou Estoque. Use Renomear com o campo vazio para voltar ao nome do cadastro ou do canal.")},
            {heading:qsTr("Conjuntos do mosaico"),
             body:qsTr("Abra Conjuntos no Mosaico para salvar canais na ordem desejada e alternar entre grupos. Escolha Todos os canais para voltar à grade geral. O conjunto selecionado é lembrado ao reabrir o Visnexo.")},
            {heading:qsTr("Estado dos canais"),
             body:qsTr("O resumo do Mosaico conta os canais com vídeo, as gravações ativas e as fontes que pararam de receber quadros em todas as páginas do conjunto. Use Sem novos quadros para localizar esses canais e clique novamente para voltar à grade.")},
            {heading:qsTr("Tela cheia"),
             body:qsTr("Dê dois cliques para ampliar e repita para ocupar a tela inteira. F11 projeta a grade. Esc volta uma etapa. Use a roda para zoom e arraste para reposicionar a imagem.")+" "+qsTr("Use Configurar ronda para salvar de 5 a 120 segundos por página para o conjunto aberto ou para Todos os canais. Com duas ou mais páginas, selecione Iniciar ronda. A ronda pausa ao ampliar um canal, durante a configuração ou ao filtrar fontes sem novos quadros. Ao trocar de conjunto, sair do Mosaico ou sair da tela cheia, a ronda para.")}
        ]},
        {page:10,name:"Mapas",title:qsTr("Mapas"),sections:[
            {heading:qsTr("Criar ou importar uma planta"),
             body:qsTr("Em Monitoramento → Mapas, selecione Adicionar planta. Para desenhar, escolha Criar planta e selecione o formato horizontal, vertical ou panorâmico. Para usar uma planta existente, importe uma imagem PNG, JPEG ou BMP. A imagem é copiada para o acervo local. Use o seletor para alternar entre plantas de andares, imóveis ou instalações diferentes.")},
            {heading:qsTr("Desenhar e organizar áreas"),
             body:qsTr("Em Áreas, arraste na planta e escolha o tipo do elemento: área, parede, porta ou portão. Você pode editar o nome, o tipo e os limites ou remover o elemento. Com a escala definida, use Inserir por medidas ou Edite o elemento para informar posição, largura e altura em metros.")},
            {heading:qsTr("Escala, zoom e andares"),
             body:qsTr("Em Dimensões da planta, digite a largura e a altura reais de toda a planta. A escala usa a borda esquerda e o topo como origem. A grade das plantas desenhadas acompanha as medidas. Em plantas importadas, informe as medidas correspondentes às bordas da imagem. Use os botões de zoom ou Ctrl e a roda para ampliar, arraste o fundo ou use as barras para navegar e clique em Ajustar à tela para voltar à visão geral.")+" "+
                 qsTr("Use Local e andar para associar plantas a um mesmo prédio, residência ou propriedade. Escolha um local existente ao cadastrar outros andares e use o filtro de locais para ver apenas suas plantas. Subsolos, térreos e áreas externas também podem receber nomes próprios.")},
            {heading:qsTr("Posicionar e abrir câmeras"),
             body:qsTr("Em Câmeras, escolha um canal e clique em Adicionar câmera. Arraste o marcador ou use as setas do teclado quando ele estiver em foco. Dê dois cliques no marcador ou selecione Abrir canal para ampliar o canal no Mosaico. Cada posição fica salva proporcionalmente à planta. Use Remover marcador para retirar só a marcação.")+" "+
                 qsTr("Se a escala estiver definida, abra Posição da câmera para digitar as distâncias da esquerda e do topo em metros.")},
            {heading:qsTr("Estados dos canais"),
             body:qsTr("Verde indica vídeo ativo, cinza indica canal inativo e azul indica uma fonte abrindo. Amarelo indica falta de quadros ou reconexão. Vermelho indica erro da fonte ou da gravação. A lista e o marcador identificam o estado, e a planta pode ser renomeada ou excluída mantendo as câmeras e as gravações.")}
        ]},
        {page:6,name:"Gravações",title:qsTr("Gravações"),sections:[
            {heading:qsTr("Linha do tempo"),
             body:qsTr("Escolha um canal e o dia, depois mova o cursor para ver se há vídeo naquele horário. Clique em um trecho para abrir o visor. Os espaços entre trechos indicam períodos sem vídeo indexado. A linha do tempo usa a hora local do computador e inclui gravações finalizadas com horário de captura.")},
            {heading:qsTr("Acompanhar e repetir cópias"),
             body:qsTr("A lista de gravações novas mostra o estado da cópia secundária. Use Repetir cópia quando ela falhar e o vídeo original e o destino estiverem disponíveis. A tentativa usa a pasta secundária registrada na gravação. Em pastas sincronizadas, o estado mostra a cópia local.")},
            {heading:qsTr("Escolher o destino"),
             body:qsTr("Abra a fonte no Mosaico. Em Pasta, escolha onde guardar os vídeos. Selecione o canal, a imagem, os FPS, a resolução e a duração de cada arquivo. Inicie a gravação e confira o estado do canal.")},
            {heading:qsTr("Quando gravar"),
             body:qsTr("Contínua grava até você parar. Diária usa o horário local e exige o aplicativo aberto e a fonte ativa. Para Movimento ou Detecção IA, ligue o módulo correspondente e ajuste o tempo antes e depois do evento.")},
            {heading:qsTr("Gravar continuamente"),
             body:qsTr("Escolha o canal, selecione Contínua e clique em Gravar continuamente. Se precisar, escolha a pasta principal. 1, 5, 15 ou 30 min é a duração de cada AVI. Ao fechar um arquivo, a gravação continua em outro. Pausar interrompe temporariamente, e Finalizar encerra a sessão. Para um vídeo que para sozinho, use Gravar clipe.")},
            {heading:qsTr("Reproduzir e exportar"),
             body:qsTr("Filtre por canal ou data. Libere C1 para reproduzir. Exporte o vídeo inteiro ou use Selecionar trecho para definir início e fim. O formato AVI não inclui áudio. Verifique o espaço livre regularmente.")},
            {heading:qsTr("Clipes e segunda cópia"),
             body:qsTr("Escolha de 5 segundos a 10 minutos e use Gravar clipe. Em Destinos, escolha a pasta principal e, se quiser, uma pasta secundária. Cada segmento finalizado é copiado. Para usar a nuvem, escolha uma pasta sincronizada pelo serviço no Windows.")},
            {heading:qsTr("Espaço no disco e na nuvem"),
             body:qsTr("Destinos mostra o espaço disponível no volume da pasta principal e da secundária. Durante a gravação, o Visnexo verifica o volume periodicamente e avisa quando há pouco espaço. Em pastas sincronizadas, confira a cota da conta, o envio e os erros no OneDrive, Google Drive ou outro serviço. Uma cópia local concluída pode ainda estar aguardando sincronização.")}
        ]},
        {page:8,name:"Capturas",title:qsTr("Capturas"),sections:[
            {heading:qsTr("Salvar uma imagem"),
             body:qsTr("Selecione o canal, a vista e o álbum antes de clicar em Capturar. Todos os álbuns salva em Geral. No Mosaico, Capturar visíveis guarda uma imagem original de cada canal visível com vídeo atualizado.")},
            {heading:qsTr("Organizar álbuns"),
             body:qsTr("Clique na miniatura para ampliar. Use o lápis para renomear ou mover a imagem. Digite um nome novo para criar um álbum. A busca aceita nome, data, hora ou canal. A data indica quando o quadro foi lido.")},
            {heading:qsTr("Cópias externas"),
             body:qsTr("Exportar cria um PNG independente. Mover ou apagar a captura na galeria não altera essa cópia.")}
        ]},
        {page:1,name:"Eventos",title:qsTr("Eventos"),sections:[
            {heading:qsTr("Encontrar a gravação de um evento"),
             body:qsTr("Use Filtros para escolher câmera cadastrada, datas e classificação. Abrir gravação procura um segmento finalizado da mesma sessão que cubra o momento do evento. O visor abre no quadro correspondente. Para reproduzir a partir dele, deixe o canal C1 disponível. Os eventos antigos continuam acessíveis na lista, com o vínculo disponível em novas sessões gravadas pela versão 1.7.0.")},
            {heading:qsTr("O que é um evento"),
             body:qsTr("Um evento registra o início de um episódio detectado por mudanças entre quadros. Pessoas, animais, faróis, chuva e sombras podem dispará-lo. Quadro é o número da imagem na sessão. A porcentagem indica quanto da área analisada mudou. Se houver uma região de interesse, a porcentagem é calculada dentro dela. A porcentagem não é confiança da IA.")},
            {heading:qsTr("Reduzir o volume"),
             body:qsTr("Em uma instalação nova, o intervalo inicial é de 30 segundos por canal. Aumente o intervalo para guardar menos eventos ou reduza a sensibilidade em Ajustar canal. Use Sem limite para registrar cada novo episódio detectado. Aumentar o intervalo não muda o gatilho das gravações por movimento.")},
            {heading:qsTr("Pausar o registro"),
             body:qsTr("Desmarque Registrar eventos em todos os canais para interromper novos registros e miniaturas. O vídeo e as gravações por movimento continuam. Ao reativar, apenas novos episódios elegíveis entram na lista. A preferência fica salva.")},
            {heading:qsTr("Câmera, miniaturas e revisão"),
             body:qsTr("Cada evento novo guarda o canal e o nome que ele tinha na hora, com preferência pelo nome do canal. Filtre a lista por canal. Em Ajustar canal, ligue Salvar miniaturas para guardar uma imagem nos próximos eventos. Classificar evento atribui um rótulo ao episódio inteiro. Anotar imagem abre a miniatura para desenhar caixas em objetos. Use a Lixeira para retirar registros existentes. Acima de 200 eventos ativos, os mais antigos vão para a lixeira.")}
        ]},
        {page:2,name:"Registros",title:qsTr("Registros"),sections:[
            {heading:qsTr("Marcar observações"),
             body:qsTr("Use Marcar no Monitor ou Anotar imagem em um evento com miniatura. Arraste para desenhar uma caixa por objeto e escolha a categoria. Confira as sugestões da IA. Para uma imagem sem objetos de interesse, selecione a opção de exemplo negativo.")},
            {heading:qsTr("Preparar dados"),
             body:qsTr("Informe local e notas. Use Pendente se ainda não escolheu entre Treino, Validação e Teste. Mantenha a mesma sessão ou local no mesmo conjunto. Salvar registro guarda uma imagem mesmo com Miniaturas desligadas.")},
            {heading:qsTr("Exportar resultados"),
             body:qsTr("Filtre os registros antes de exportar. O relatório CSV contém dados sem imagens. A exportação JSONL inclui imagens e marcações. Proteja a pasta de destino.")}
        ]},
        {page:3,name:"Histórico",title:qsTr("Histórico"),sections:[
            {heading:qsTr("Consultar sessões"),
             body:qsTr("Encerre uma fonte para consultar a sessão. Cada linha mostra data, fonte, resolução, quadros lidos, FPS e quadros pulados na prévia. Para procurar um vídeo salvo, abra Gravações.")},
            {heading:qsTr("Entender o desempenho"),
             body:qsTr("FPS indica quantos quadros são lidos por segundo. P50 e P95 resumem o tempo de processamento em milissegundos. Se a prévia pular muitos quadros, reduza a resolução ou a quantidade de canais ativos e compare outra sessão.")}
        ]},
        {page:4,name:"Lixeira",title:qsTr("Lixeira"),sections:[
            {heading:qsTr("Selecionar em lote"),
             body:qsTr("Marque itens individuais, use Esta página para os itens exibidos ou Todos para incluir todas as páginas do filtro atual. Confira a quantidade antes de confirmar. Limpar seleção desfaz a seleção.")},
            {heading:qsTr("Restaurar ou excluir"),
             body:qsTr("Restaurar devolve o item à origem. Se um arquivo já existe no destino, verifique o nome e a pasta. Excluir de vez é irreversível. Revise a seleção e mantenha cópias dos arquivos importantes.")},
            {heading:qsTr("Arquivos locais"),
             body:qsTr("Para mover um arquivo local, pare a captura e escolha o arquivo. Ele precisa estar na mesma unidade da lixeira do Visnexo. Confira as permissões e feche programas que estejam usando o arquivo.")}
        ]},
        {page:7,name:"Sobre",title:qsTr("Sobre"),sections:[
            {heading:qsTr("Idioma e aparência"),
             body:qsTr("Altere o idioma na barra superior ou em Mais → Sobre. A escolha fica salva na sua conta de usu?rio. O botão de sol ou lua alterna entre os temas claro e escuro.")},
            {heading:qsTr("Navegação e atalhos"),
             body:qsTr("Pressione F1 em uma página para ler a ajuda correspondente. Pesquise uma palavra, escolha um tópico e use Abrir página para ir até ele. Tab e Shift+Tab percorrem os controles. Sobre mostra a versão e os atalhos de visualização.")}
        ]}
    ]
    function normalize(value){
        return value.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g,"")
    }
    readonly property var results:{
        const words=normalize(search.text.trim()).split(/\s+/)
        return topics.filter(topic=>{
            const content=normalize(topic.title+" "+topic.sections.map(s=>s.heading+" "+s.body).join(" "))
            return words.every(word=>content.includes(word))
        })
    }
    readonly property var current:results.find(t=>t.page===selectedPage) || results[0] || null
    onCurrentChanged:article.contentY=0
    function showTopic(page){
        search.clear()
        selectedPage=page
        Qt.callLater(function(){
            menu.positionViewAtIndex(guide.results.findIndex(t=>t.page===page),ListView.Contain)
            search.forceActiveFocus()
        })
    }
    RowLayout {
        Visnexo.SearchField {
            id:search;objectName:"helpSearch"
            Layout.fillWidth:true
            placeholderText:qsTr("Pesquisar na ajuda")
            onAccepted:if(guide.current)guide.selectedPage=guide.current.page
        }
        AppButton {theme:guide.host;text:"Limpar";glyph:"Fechar";enabled:search.text.length>0;onClicked:{search.clear();search.forceActiveFocus()}}
    }
    RowLayout {
        Layout.fillHeight:true
        spacing:14
        ListView {
            id:menu
            Layout.preferredWidth:Math.min(235,guide.width*0.26)
            Layout.fillHeight:true
            clip:true;spacing:4
            model:guide.results
            ScrollBar.vertical:ScrollBar {}
            delegate:AppButton {
                required property var modelData
                objectName:"helpTopic"+modelData.page
                width:menu.width-10
                theme:guide.host
                text:modelData.name
                selected:!!guide.current && modelData.page===guide.current.page
                onClicked:{guide.selectedPage=modelData.page;article.contentY=0}
            }
        }
        Rectangle {
            Layout.fillWidth:true;Layout.fillHeight:true
            color:guide.host.surface;radius:12;border.color:guide.host.line
            EmptyState {
                theme:guide.host;glyph:"Buscar";visible:!guide.current
                heading:qsTr("Nenhum resultado");hint:qsTr("Altere os filtros ou limpe a pesquisa.")
            }
            ColumnLayout {
                anchors.fill:parent;anchors.margins:16;spacing:12
                visible:!!guide.current
                RowLayout {
                    Label {
                        Layout.fillWidth:true;font.pixelSize:22;font.bold:true
                        text:guide.current ? guide.current.title:""
                        color:guide.host.ink;elide:Text.ElideRight
                    }
                    AppButton {
                        objectName:"helpOpenPage"
                        theme:guide.host;glyph:"Próxima";text:"Abrir página"
                        onClicked:if(guide.current){
                            guide.host.selectTab(guide.current.page)
                        }
                    }
                }
                Rectangle {Layout.fillWidth:true;implicitHeight:1;color:guide.host.line}
                Flickable {
                    id:article
                    Layout.fillWidth:true;Layout.fillHeight:true
                    contentWidth:width;contentHeight:body.implicitHeight
                    clip:true;boundsBehavior:Flickable.StopAtBounds
                    ScrollBar.vertical:ScrollBar {}
                    activeFocusOnTab:true
                    Keys.onDownPressed:contentY=Math.min(Math.max(0,contentHeight-height),contentY+48)
                    Keys.onUpPressed:contentY=Math.max(0,contentY-48)
                    Column {
                        id:body;width:Math.max(0,article.width-16);spacing:18
                        Repeater {
                            model:guide.current ? guide.current.sections:[]
                            Column {
                                required property var modelData
                                width:body.width;spacing:5
                                Label {width:parent.width;text:parent.modelData.heading;color:guide.host.green;font.bold:true;font.pixelSize:16;wrapMode:Text.WordWrap}
                                Label {width:parent.width;text:parent.modelData.body;color:guide.host.ink;font.pixelSize:14;lineHeight:1.18;wrapMode:Text.WordWrap}
                            }
                        }
                    }
                }
            }
        }
    }
}
