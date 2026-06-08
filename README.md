# 🐝 CyberNectar | O Futuro da Apicultura

Um sistema completo de automação e segurança projetado especificamente para apicultores, unindo a natureza com a tecnologia da Internet das Coisas (IoT).

---
## 🎯 Objetivo do Projeto

Monitorar simultaneamente três colmeias em tempo real, acompanhando temperatura, peso (produção de mel) e segurança contra roubos ou acidentes. Todos os dados são processados localmente e enviados para um aplicativo em nuvem (Blynk), permitindo o controle total na palma da mão.

---
## 🛠️ Principais Funcionalidades

### 🌡️ Monitoramento Térmico e Climatização Automática
O sistema calcula a temperatura média das colmeias utilizando sensores DS18B20 e age de forma autônoma:
* **Ventilação:** Liga automaticamente se a temperatura passar de 34°C e desliga ao cair para 32°C.
* **Aquecimento:** Ativa se a temperatura cair abaixo de 26°C e desliga ao atingir 28°C.
* **Alertas Críticos:** Envia aviso para o aplicativo se o clima entrar em faixas perigosas (abaixo de 22°C ou acima de 38°C).

### ⚖️ Acompanhamento de Produção (Peso)
* **Balança Independente:** Pesa as três colmeias individualmente usando módulos HX711.
* **Detecção de Colheita/Furto:** Monitora quedas bruscas de peso. Se uma colmeia perder mais de 0,5 kg de uma vez, dispara um alerta indicando possível remoção de favos.

### 🚨 Sistema Antifurto e Segurança Integrada
* **Tombo e Impacto:** O sensor MPU6050 detecta inclinações maiores que 60 graus ou pancadas fortes na estrutura.
* **Modo Roubo:** Decreta estado de emergência após 40 segundos de movimento constante.
* **Rastreamento GPS:** Em caso de roubo, o módulo Neo-6M envia um link direto do Google Maps com a localização atualizada para o aplicativo.

### 📱 Interface de Dados (Local e Nuvem)
* **Local (Painel Físico):** 4 telas LCD mostram o peso e a temperatura individual de cada caixa, além das médias gerais, status da climatização e alertas visuais.
* **Nuvem (Blynk IoT):** Dashboard digital via Wi-Fi para monitorar todos os dados remotamente, com sistema de reconexão automática em caso de queda de internet.

---
## 💻 Stack de Hardware Utilizado

| Componente | Função no Projeto |
| :--- | :--- |
| **Arduino UNO R4 WiFi** | O "cérebro" do projeto (Processamento, Lógica e Conexão Web) |
| **DS18B20** | Sensores de Temperatura (5 unidades) |
| **HX711** | Módulos e Células de Carga para pesagem |
| **MPU6050** | Giroscópio e Acelerômetro para detecção de movimento |
| **GPS Neo-6M** | Rastreamento geográfico em tempo real |
| **Relés** | Atuadores para Ventilação (Coolers) e Aquecimento (Resistências) |
| **Displays LCD 16x2 (I2C)** | Interface de visualização física (4 unidades) |

---
## 📁 Estrutura de Arquivos

| Pasta/Arquivo | Descrição                                          |
|---------------|----------------------------------------------------|
| `cybernectar.ino` | Código principal do Arduino (Lógica, Sensores e Wi-Fi) |
| `README.md`   | Documentação e apresentação do projeto             |
