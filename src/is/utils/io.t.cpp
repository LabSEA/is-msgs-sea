#include <cstdio>
#include <fstream>
#include "boost/filesystem.hpp"
#include "google/protobuf/util/message_differencer.h"
#include "gtest/gtest.h"
#include "io.hpp"
#include "is/msgs/common.pb.h"

namespace {

TEST(IOTests, LoadAndSave) {
  is::common::Tensor tensor;
  tensor.add_doubles(1.2);
  tensor.add_doubles(2.3);
  tensor.add_doubles(3.4);

  boost::filesystem::remove_all("hodor");
  EXPECT_THROW(is::load("hodor", &tensor), std::runtime_error);

  // Invalid Extensions
  std::ofstream os("hodor");
  os.close();
  EXPECT_THROW(is::load("hodor", &tensor), std::runtime_error);
  EXPECT_THROW(is::save("hodor", tensor), std::runtime_error);

  // Json back to back
  {
    is::common::Tensor other_tensor;
    is::common::SyncRequest sr;
    boost::filesystem::remove_all("hodor.json");

    EXPECT_NO_THROW(is::save("hodor.json", tensor));
    EXPECT_NO_THROW(is::load("hodor.json", &other_tensor));
    ASSERT_TRUE(google::protobuf::util::MessageDifferencer::Equals(tensor, other_tensor));
    EXPECT_THROW(is::load("hodor.json", &sr), std::runtime_error);
  }

  // Prototxt back to back
  {
    is::common::Tensor other_tensor;
    is::common::SyncRequest sr;
    boost::filesystem::remove_all("hodor.prototxt");

    EXPECT_NO_THROW(is::save("hodor.prototxt", tensor));
    EXPECT_NO_THROW(is::load("hodor.prototxt", &other_tensor));
    ASSERT_TRUE(google::protobuf::util::MessageDifferencer::Equals(tensor, other_tensor));
    EXPECT_THROW(is::load("hodor.prototxt", &sr), std::runtime_error);
  }

  // Multidirectory creation
  {
    // should fail, hodor is also a file
    EXPECT_THROW(is::save("hodor/hodor/hodor/hodor.prototxt", tensor), std::runtime_error);

    boost::filesystem::remove_all("hodor");
    EXPECT_NO_THROW(is::save("hodor/hodor/hodor/hodor.prototxt", tensor));
  }
}

TEST(IOTests, ProtobufWriterReader) {
  // back-to-back test
  {
    boost::filesystem::remove_all("tensors");

    // write messages on file
    is::ProtobufWriter writer("tensors");
    for (auto n = 0; n < 1000; n++) {
      is::common::Tensor tensor;
      tensor.add_doubles(1 * n);
      tensor.add_doubles(2 * n);
      tensor.add_doubles(3 * n);
      ASSERT_NO_THROW(writer.insert(tensor));
    }
    writer.close();

    // read messages from file and assert
    is::ProtobufReader reader("tensors");
    for (auto n = 0; n < 1000; n++) {
      is::common::Tensor tensor;
      ASSERT_TRUE(reader.next(&tensor));
      is::common::Tensor base_tensor;
      base_tensor.add_doubles(1 * n);
      base_tensor.add_doubles(2 * n);
      base_tensor.add_doubles(3 * n);
      ASSERT_TRUE(google::protobuf::util::MessageDifferencer::Equals(base_tensor, tensor));
    }

    is::common::Tensor tensor;
    ASSERT_FALSE(reader.next(&tensor));
    boost::filesystem::remove_all("tensors");
  }

  // reading empty file test
  {
    is::ProtobufWriter writer("tensors");
    writer.close();
    is::ProtobufReader reader("tensors");
    is::common::Tensor tensor;
    ASSERT_FALSE(reader.next(&tensor));
    boost::filesystem::remove_all("tensors");
  }

  // constructors test
  {
    // try to write on a invalid file
    EXPECT_THROW(is::ProtobufWriter{"/this/path/does/not/"}, std::runtime_error);

    // try to read from an invalid file
    EXPECT_THROW(is::ProtobufReader{"tensors"}, std::runtime_error);
  }
}

TEST(IOTests, RejectsTruncatedLengthAndPayload) {
  for (const auto& bytes : {std::string("\x80", 1), std::string("\x05\x10\x01", 3)}) {
    {
      std::ofstream output("truncated-record", std::ios::binary);
      output.write(bytes.data(), bytes.size());
    }
    is::ProtobufReader reader("truncated-record");
    is::common::Tensor tensor;
    EXPECT_THROW(reader.next(&tensor), std::runtime_error);
  }
  boost::filesystem::remove("truncated-record");
}

TEST(IOTests, ClosedStreamsRejectOperations) {
  is::ProtobufWriter writer("closed-record");
  writer.close();
  is::common::Tensor tensor;
  EXPECT_THROW(writer.insert(tensor), std::runtime_error);
  is::ProtobufReader reader("closed-record");
  reader.close();
  EXPECT_THROW(reader.next(&tensor), std::runtime_error);
  EXPECT_NO_THROW(writer.close());
  EXPECT_NO_THROW(reader.close());
  boost::filesystem::remove("closed-record");
}

TEST(IOTests, LegacyNextKeepsMergeSemantics) {
  {
    is::ProtobufWriter writer("merge-records");
    is::common::Tensor tensor;
    tensor.add_doubles(1.0);
    writer.insert(tensor);
    tensor.set_doubles(0, 2.0);
    writer.insert(tensor);
    writer.close();
  }
  is::ProtobufReader reader("merge-records");
  is::common::Tensor tensor;
  ASSERT_TRUE(reader.next(&tensor));
  ASSERT_TRUE(reader.next(&tensor));
  ASSERT_EQ(tensor.doubles_size(), 2);
  EXPECT_EQ(tensor.doubles(0), 1.0);
  EXPECT_EQ(tensor.doubles(1), 2.0);
  boost::filesystem::remove("merge-records");
}

TEST(IOTests, ReadNextReplacesRecordsAndPreservesDestinationAtEof) {
  {
    is::ProtobufWriter writer("replace-records");
    is::common::Tensor tensor;
    tensor.add_doubles(1.0);
    writer.insert(tensor);
    tensor.set_doubles(0, 2.0);
    writer.insert(tensor);
    writer.insert(is::common::Tensor{});
    writer.close();
  }
  is::ProtobufReader reader("replace-records");
  is::common::Tensor tensor;
  tensor.add_doubles(99.0);
  ASSERT_TRUE(reader.read_next(&tensor));
  ASSERT_EQ(tensor.doubles_size(), 1);
  EXPECT_EQ(tensor.doubles(0), 1.0);
  ASSERT_TRUE(reader.read_next(&tensor));
  ASSERT_EQ(tensor.doubles_size(), 1);
  EXPECT_EQ(tensor.doubles(0), 2.0);
  ASSERT_TRUE(reader.read_next(&tensor));
  EXPECT_EQ(tensor.doubles_size(), 0);
  tensor.add_doubles(77.0);
  EXPECT_FALSE(reader.read_next(&tensor));
  ASSERT_EQ(tensor.doubles_size(), 1);
  EXPECT_EQ(tensor.doubles(0), 77.0);
  boost::filesystem::remove("replace-records");
}

TEST(IOTests, ReadNextPreservesDestinationOnMalformedRecord) {
  {
    std::ofstream output("malformed-record", std::ios::binary);
    const std::string bytes("\x05\x10\x01", 3);
    output.write(bytes.data(), bytes.size());
  }
  is::ProtobufReader reader("malformed-record");
  is::common::Tensor tensor;
  tensor.add_doubles(99.0);
  auto original = tensor.SerializeAsString();
  EXPECT_THROW(reader.read_next(&tensor), std::runtime_error);
  EXPECT_EQ(tensor.SerializeAsString(), original);
  EXPECT_THROW(reader.next(nullptr), std::invalid_argument);
  EXPECT_THROW(reader.read_next(nullptr), std::invalid_argument);
  boost::filesystem::remove("malformed-record");
}

TEST(IOTests, RejectsOversizedRecordBeforeParsing) {
  {
    std::ofstream output("oversized-record", std::ios::binary);
    const std::string bytes("\xff\xff\xff\xff\x0f", 5);
    output.write(bytes.data(), bytes.size());
  }
  is::ProtobufReader reader("oversized-record");
  is::common::Tensor tensor;
  EXPECT_THROW(reader.next(&tensor), std::runtime_error);
  boost::filesystem::remove("oversized-record");
}

#ifdef __linux__
TEST(IOTests, ReportsWriteFailure) {
  is::common::Tensor tensor;
  is::ProtobufWriter writer("/dev/full");
  writer.insert(tensor);
  EXPECT_THROW(writer.close(), std::runtime_error);

  boost::filesystem::remove("full-device.json");
  boost::filesystem::create_symlink("/dev/full", "full-device.json");
  EXPECT_THROW(is::save("full-device.json", tensor), std::runtime_error);
  boost::filesystem::remove("full-device.json");
}
#endif

}  // namespace
