"""Wire compatibility and acquisition metadata for annotations and image batches."""

import pytest
from google.protobuf import descriptor_pb2, descriptor_pool, message_factory
from is_msgs import image_pb2
from is_msgs.common_pb2 import Header
from is_msgs.image_pb2 import TIMESTAMP_SOURCE_CAMERA, Image, Images, ObjectAnnotations

# Produced with the published is-msgs-sea 1.3.2, before annotations had a header.
LEGACY_ANNOTATIONS = bytes.fromhex(
    "0a0f0a06706572736f6e10071d0000403f120608e003108005182a"
)


def legacy_annotation_type():
    pool = descriptor_pool.DescriptorPool()
    added = set()

    def add_dependencies(file):
        for dependency in file.dependencies:
            add_dependencies(dependency)
            if dependency.name not in added:
                pool.AddSerializedFile(dependency.serialized_pb)
                added.add(dependency.name)

    add_dependencies(image_pb2.DESCRIPTOR)
    old = descriptor_pb2.FileDescriptorProto()
    image_pb2.DESCRIPTOR.CopyToProto(old)
    for message in list(old.message_type):
        if message.name == "Images":
            old.message_type.remove(message)
        elif message.name == "ObjectAnnotations":
            for index in reversed(range(len(message.field))):
                if message.field[index].name in {"header", "image_sequence"}:
                    del message.field[index]
            message.ClearField("oneof_decl")
    pool.AddSerializedFile(old.SerializeToString())
    descriptor = pool.FindMessageTypeByName("is.vision.ObjectAnnotations")
    return message_factory.GetMessageClass(descriptor)


def test_legacy_annotations_preserve_bytes_and_can_receive_the_capture_header():
    annotations = ObjectAnnotations.FromString(LEGACY_ANNOTATIONS)
    assert not annotations.HasField("header")
    assert annotations.SerializeToString(deterministic=True) == LEGACY_ANNOTATIONS
    image = Image(sequence=42, header=Header(frame_id="camera-left"))
    image.header.stamp.FromNanoseconds(1_700_000_000_123_456_789)
    annotations.header.CopyFrom(image.header)
    annotations.image_sequence = image.sequence

    restored = ObjectAnnotations.FromString(annotations.SerializeToString())
    assert restored.header == image.header
    assert restored.frame_id == 42
    assert restored.image_sequence == 42
    assert restored.HasField("image_sequence")
    assert restored.objects[0].label == "person"
    assert restored.resolution.width == 640
    assert restored.resolution.height == 480


def test_old_readers_can_ignore_the_added_annotation_fields():
    annotations = ObjectAnnotations.FromString(LEGACY_ANNOTATIONS)
    annotations.header.frame_id = "camera-left"
    annotations.header.stamp.FromNanoseconds(1_700_000_000_123_456_789)
    annotations.image_sequence = 0
    old = legacy_annotation_type().FromString(annotations.SerializeToString())
    assert old.frame_id == 42
    assert old.objects[0].label == "person"
    old.DiscardUnknownFields()
    assert old.SerializeToString(deterministic=True) == LEGACY_ANNOTATIONS


@pytest.mark.parametrize(
    "message_type,field", [(Images, "sequence"), (ObjectAnnotations, "image_sequence")]
)
@pytest.mark.parametrize("value", [0, 2**64 - 1])
def test_optional_sequences_distinguish_absence_from_zero(message_type, field, value):
    message = message_type()
    assert not message.HasField(field)
    assert message.SerializeToString() == b""
    setattr(message, field, value)
    assert message.HasField(field)
    encoded = message.SerializeToString()
    assert encoded != b""
    restored = message_type.FromString(encoded)
    assert restored.HasField(field)
    assert getattr(restored, field) == value
    restored.ClearField(field)
    assert not restored.HasField(field)
    assert restored.SerializeToString() == b""


def test_empty_detections_still_identify_the_observed_frame():
    annotations = ObjectAnnotations(header=Header(frame_id="camera-left"))
    annotations.header.stamp.FromNanoseconds(1_700_000_000_123_456_789)
    restored = ObjectAnnotations.FromString(annotations.SerializeToString())
    assert not restored.objects
    assert restored.header == annotations.header


def test_image_batch_retains_order_and_individual_capture_metadata():
    newer = Image(data=b"\xff\xd8jpeg\xff\xd9", sequence=42,
                  timestamp_source=TIMESTAMP_SOURCE_CAMERA, header=Header(frame_id="camera-left"))
    older = Image(uri="https://example.invalid/right.png", sequence=7,
                  timestamp_source=TIMESTAMP_SOURCE_CAMERA, header=Header(frame_id="camera-right"))
    newer.header.stamp.FromNanoseconds(1_700_000_000_005_000_000)
    older.header.stamp.FromNanoseconds(1_700_000_000_000_000_000)
    batch = Images(images=[newer, older])
    batch.header.stamp.CopyFrom(newer.header.stamp)

    restored = Images.FromString(batch.SerializeToString())
    assert list(restored.images) == [newer, older]
    assert restored.header.stamp == newer.header.stamp
    assert restored.header.frame_id == ""
    assert restored.images[0].WhichOneof("content") == "data"
    assert restored.images[1].WhichOneof("content") == "uri"
    assert restored.images[0].header.stamp != restored.images[1].header.stamp


def test_empty_and_partial_batches_need_no_synthetic_timestamp():
    empty = Images.FromString(Images().SerializeToString())
    assert not empty.images
    assert not empty.HasField("header")
    partial = Images(images=[Image(data=b"jpeg")])
    restored = Images.FromString(partial.SerializeToString())
    assert len(restored.images) == 1
    assert not restored.images[0].HasField("header")
    assert not restored.HasField("header")
