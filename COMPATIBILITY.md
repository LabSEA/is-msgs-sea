# Política de compatibilidade

`is-msgs-sea` segue regras de evolução aditiva do Protobuf:

- nomes e números de campos existentes, tipos escalares/de mensagem, nomes de
  enums e números de enums não são alterados;
- tags e nomes removidos devem ser declarados como `reserved` em uma versão
  futura;
- novos campos devem usar novos números de tag, e leitores antigos devem
  ignorá-los;
- os bytes Protobuf serializados, e não a saída JSON, definem a
  compatibilidade do wire;
- as versões Python suportam Python 3.10–3.14 com Protobuf 5–7.

A CI compara a superfície atual dos descritores com a tag `v1.1.18`.
Também compara com a release estável mais recente alcançável no histórico,
usando `--latest-release`, para proteger as adições posteriores. Na validação
de uma tag de release limpa, essa tag é excluída para evitar uma comparação
consigo mesma; durante o desenvolvimento, a release já ancestral é protegida.
O arquivo `validate.proto` permaneceu intencionalmente inalterado na 1.2.0,
pois suas extensões fazem parte dessa superfície.

O checker também protege extensões (inclusive validate.rules), presença,
oneofs por nome, mapas, defaults, packing efetivo, reservas, serviços e as
opções de arquivo que alteram APIs geradas. Ele rejeita remoções mesmo quando
reservadas; remoções pertencem a uma major com revisão de migração. Reservas
podem ser ampliadas. Opções customizadas de validação exigem revisão semântica
separada: mudar uma regra não é uma mudança de formato binário.

O checker também preserva o arquivo de origem de messages, enums, extensões e
serviços, incluindo símbolos aninhados. Mover um símbolo pode quebrar imports
Python e includes C++ mesmo preservando seu FQN e seus bytes. Um plano com
`import public` exige revisão explícita das APIs de cada linguagem; o checker
conservador continua rejeitando a movimentação. Em enums com aliases, adicionar
um alias ao final é permitido; trocar o primeiro nome de um número existente
muda sua representação canônica em JSON/TextFormat e é rejeitado. A opção
proto2 `message_set_wire_format` também deve permanecer estável.

A lista de schemas de Python e C++ é `src/schema_manifest.txt`. Ao adicionar um
schema, atualize esse manifesto; a geração falha se houver drift. A geração só
substitui artefatos após sucesso do protoc e usa replace atômico por arquivo;
ela não é uma transação de todo o diretório sob interrupção do sistema.

Desde a 1.4.0, as sequências novas de `Images` e `ObjectAnnotations` usam
`optional uint64` de proto3. Presença não significa obrigatoriedade: ausência
e valor zero são distintos. O campo legado `Image.sequence` mantém sua
semântica anterior. O CMake exige Protobuf C++ >=3.20, alinhado à versão
3.20.0 fixada pelo Conan; a matriz CMake usa Ubuntu 24.04 para oferecer um
compilador nativo com suporte a esses campos opcionais.

Para comparar outra referência Git local, use
`python scripts/check_descriptor_compatibility.py --baseline-ref <ref>`.
O default continua sendo a tag upstream `v1.1.18`, buscada pela CI.
