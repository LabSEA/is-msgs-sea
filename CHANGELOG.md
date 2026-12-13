# Registro de alterações

## 1.4.0

- Adiciona `ObjectAnnotations.header` com o timestamp da observação e o frame
  de coordenadas, preservando os campos e tags existentes.
- Adiciona `Images` com uma lista de `Image` e um header de referência do lote,
  preservando os metadados e timestamps de cada imagem.
- Acrescenta sequências opcionais com presença explícita: `Images.sequence`
  identifica o lote e `ObjectAnnotations.image_sequence` referencia a imagem
  de origem. Zero é um valor válido, distinto de campo ausente.
- Declara Protobuf C++ >=3.20 no CMake, conforme a receita Conan, e usa Ubuntu
  24.04 no job CMake para compilar os campos proto3 opcionais.
- Adiciona `ProtobufReader.read_next()` para substituir registros sem acumular
  campos, preservando o destino em EOF ou erro. `next()` mantém o merge legado.
- Detecta registros truncados, streams fechados, tamanhos excessivos e falhas
  de leitura, serialização e escrita; normaliza timestamps anteriores a 1970.
- Protege a localização dos símbolos Protobuf por arquivo no checker, evitando
  aprovar mudanças que preservam FQNs mas quebram imports de código gerado.
- Detecta mudança do nome canônico de aliases de enums em JSON/TextFormat e
  mudança da codificação MessageSet de mensagens proto2.
- Acrescenta regressões de compatibilidade e presença de sequência zero,
  incluindo consumo dos novos schemas em Python e C++.

## 1.3.2

- Executa testes com codegen na CI e compara descritores com a última release
  estável alcançável, além do baseline histórico.
- Adiciona CI C++ para builds estáticos e compartilhados, CTest, instalação
  CMake e consumo de pacotes Conan com `test_package`.
- Corrige a propagação pública de Protobuf e a dependência Boost.Filesystem
  nos metadados Conan; evita conflito entre target agregado e componente.
- Substitui o bootstrap global por ferramentas fixadas em ambiente virtual
  e cache Conan locais, com validação correta da versão do CMake.
- Valida dimensões, tipos, canais e tamanhos de buffers nas conversões OpenCV,
  incluindo views, cópias e matrizes não contíguas nos testes.
- Aceita os targets OpenCV/GTest fornecidos por instalações nativas e Conan.
- Amplia o checker para extensões, presença, mapas, oneofs, reservas, serviços
  e opções de arquivo; aceita reordenações semanticamente equivalentes.
- Gera Python em staging antes de substituir artefatos, remove arquivos stale
  após sucesso e transforma imports com comentários, whitespace, public e weak.
- Compartilha a lista explícita de schemas com CMake, incluindo ros.proto em C++.
- Preserva caminhos is/msgs e is/utils na instalação CMake e resolve fmt em
  downstreams. Não atualiza a linha Protobuf C++.
- Faz a publicação depender da validação e reutiliza os mesmos artefatos testados.
- Documenta JavaScript como não suportado, preservando os arquivos históricos.
- Unifica a versão Python, Conan e CMake em `.version` e instala metadados
  para consultas de versão com `find_package(is-msgs 1.3.2 CONFIG REQUIRED)`.
- Limita a exportação de fontes Conan aos arquivos necessários para compilar,
  evitando incluir o histórico Git, caches e distribuições Python antigas.
- Adiciona `AGENTS.md` com convenções de desenvolvimento e validação de releases.

## 1.3.1

- Regenera os módulos de imagem com a versão fixada do gerador Protobuf.

## 1.3.0

- Added acquisition `header`, monotonic `sequence`, and `timestamp_source` to
  `is.vision.Image` without changing the existing `data` and `uri` fields.
- Added explicit camera and gateway-receive timestamp source values for
  synchronized computer-vision pipelines.
- Verified descriptor compatibility with every message and enum from 1.1.18.

## 1.2.0

- Renamed the Python distribution to `is-msgs-sea` while preserving `is_msgs`
  imports.
- Added typed, reproducibly generated Python modules for Python 3.10–3.14 and
  Protobuf 5–7.
- Added ROS-compatible headers, precise vectors/quaternions, transforms,
  covariance-bearing pose/speed, raw/compressed images, complete scans, IMU,
  odometry, binary point clouds, `ROSMessage`, and TF schemas.
- Kept every pre-1.2 field and enum wire-compatible with 1.1.18.
- Replaced install-time compiler downloads with an explicit `codegen` extra.
- Updated the project repository and LabSEA contact metadata.
- Acknowledged OpenAI Codex assistance with modernization, compatibility review,
  type-safety work, testing, and PyPI packaging.
