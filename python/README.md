# is-msgs-sea para Python

A distribuição se chama `is-msgs-sea`; o pacote de import continua sendo
`is_msgs`, portanto o código existente não precisa mudar.

```shell
uv remove is-msgs
uv add is-msgs-sea
```

Python 3.10 a 3.14 e Protobuf 5 a 7 são suportados. Não instale
`is-msgs` e `is-msgs-sea` juntos, pois ambos fornecem `is_msgs`.

## Compilando protos da aplicação

Instale o compilador opcional e invoque o módulo sem alterar o diretório do
projeto:

```shell
uv add 'is-msgs-sea[codegen]'
uv run python -m is_msgs.utils.build --output generated proto/my_service.proto
```

Os schemas da aplicação podem manter o import canônico:

```protobuf
import "is/msgs/common.proto";
```

O wheel instalado já contém `*_pb2.py` gerados, stubs de tipos e imports
transformados. A instalação nunca baixa o `protoc` nem gera código.

## Anotações e lotes de imagens

Desde a 1.4.0, `ObjectAnnotations.header` permite preservar
o instante de captura da imagem de origem, mesmo quando não há detecções:

```python
from is_msgs.image_pb2 import TIMESTAMP_SOURCE_CAMERA, Image, Images, ObjectAnnotations

image = Image(data=b"jpeg", sequence=0, timestamp_source=TIMESTAMP_SOURCE_CAMERA)
image.header.frame_id = "camera-left"
image.header.stamp.FromNanoseconds(1_700_000_000_123_456_789)

annotations = ObjectAnnotations()
annotations.header.CopyFrom(image.header)
annotations.image_sequence = image.sequence

batch = Images(images=[image])
batch.header.stamp.CopyFrom(image.header.stamp)
batch.sequence = 0

assert annotations.HasField("image_sequence")
assert batch.HasField("sequence")
```

Um serviço agregador pode preencher `Images.images` com várias imagens. Copie
os metadados individuais e preencha o stamp do lote com a captura mais recente.
O lote preserva a ordem definida pelo produtor; as câmeras/frames são
identificados pelos headers individuais. As convenções estão em
[docs/ROS_FIELDS.md](../docs/ROS_FIELDS.md).

Os headers e as sequências são opcionais. Nas duas sequências novas, zero é
distinto de ausência; `ClearField("sequence")` ou `ClearField("image_sequence")`
remove a presença. Copie a sequência de origem somente quando o produtor da
imagem fornece uma sequência conhecida. A
`SyncedSubscription` da `is-wire-sea` 3.1.0 continua com o leitor padrão de
`Image`; o consumo automático dos novos tipos exige atualizar esse leitor ou
fornecer `timestamp_ns` por schema.
Para um leitor automático de vários tipos, associe tópicos a schemas ou informe
o tipo nos metadados do protocolo da aplicação. O corpo Protobuf no transporte
AMQP atual precisa do schema correto para ser desserializado antes de inspecionar
`header.stamp`.

## Geração reproduzível no repositório

```shell
uv sync --extra codegen
uv run python scripts/generate_python.py
git diff --exit-code
```

Gere e valide uma versão com:

```shell
uv build
uv publish --dry-run dist/*
```

Após autorização explícita, publique esses artefatos exatos com `uv publish
dist/*`.
