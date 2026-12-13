# Convenções dos campos ROS

- `Header.stamp` é um timestamp Unix dividido em segundos e nanossegundos;
  `frame_id` é copiado literalmente.
- Posições lineares, translações, velocidades, acelerações, distâncias e nuvens
  de pontos usam as convenções SI do ROS (normalmente metros e metros por segundo).
- Ângulos e velocidades angulares usam radianos e radianos por segundo.
- Quaternions usam `(x, y, z, w)` sem normalização pela biblioteca.
- Covariâncias de pose e velocidade são arrays row-major 6×6 (36 doubles).
  Covariâncias de IMU são arrays row-major 3×3 (9 doubles).
- `RawImage.data` é o buffer de imagem ROS original em ordem de linhas. `step`
  inclui o preenchimento das linhas e `is_bigendian` é preservado.
- `Image.data` contém bytes JPEG, PNG ou WebP codificados, nunca base64.
- `ObjectAnnotations.header.stamp` indica o instante da observação. Detecções
  de uma imagem devem copiar o `Image.header` de origem, inclusive quando
  `objects` estiver vazio, preservando o tempo de captura após o processamento.
  Para anotações espaciais, `header.frame_id` identifica o sistema de coordenadas
  do resultado. O campo numérico legado `frame_id` continua independente e não
  é convertido automaticamente para `header.frame_id`.
- `ObjectAnnotations.image_sequence`, quando presente, copia o `Image.sequence`
  da imagem de origem. Compare-o junto com `header.frame_id`, pois sequências
  de câmeras diferentes podem coincidir. O produtor deve omiti-lo quando não
  sabe se a imagem fornece sequência: o `Image.sequence` legado sozinho não
  distingue ausência de zero. Anotações espaciais sem uma imagem única também
  podem omitir esse campo.
- `Images.images` contém um lote na ordem escolhida pelo produtor. Cada membro
  mantém seu `header`, `sequence` e `timestamp_source`; a posição na lista não
  substitui a identificação da câmera/frame em `Image.header.frame_id`.
- `Images.sequence` identifica o lote no stream do produtor; é independente
  das sequências individuais e pode reiniciar quando o produtor reinicia.
- Ambos os novos campos de sequência são opcionais e têm presença explícita:
  zero é válido. Em Python, use `HasField("sequence")` ou
  `HasField("image_sequence")`; em C++, `has_sequence()` ou
  `has_image_sequence()`.
- O produtor de `Images` preenche `header.stamp` com o timestamp de captura
  mais recente dos membros carimbados. Esse valor é uma referência do lote;
  os timestamps individuais continuam necessários para medir a diferença entre
  capturas. Em lotes vazios ou sem timestamps, deixe o stamp do lote ausente.
  `Images.header.frame_id` só deve ser preenchido se houver um frame de
  coordenadas comum ao lote. Para câmeras com frames distintos, deixe-o vazio.
- Esses schemas transportam os metadados; não calculam timestamps nem validam
  a tolerância temporal. O serviço que forma o lote faz essa seleção.
- `PointCloud.data` e cada offset/tipo/quantidade de PointField preservam
  exatamente o layout de `sensor_msgs/PointCloud2`.
- NaN e infinito são valores de sensor válidos e não são sanitizados.
