#include "tensor/file.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/tensor_shape.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::tensor {
namespace {

// The type of NumPy of a type of TensorFlow, little-endian as the machines
// TensorFlow runs on: "<f8" for DT_DOUBLE. "" for none.
std::string_view NpyType(TF_DataType type) {
    switch (type) {
        case TF_FLOAT:
            return "<f4";
        case TF_DOUBLE:
            return "<f8";
        case TF_HALF:
            return "<f2";
        case TF_INT8:
            return "|i1";
        case TF_INT16:
            return "<i2";
        case TF_INT32:
            return "<i4";
        case TF_INT64:
            return "<i8";
        case TF_UINT8:
            return "|u1";
        case TF_UINT16:
            return "<u2";
        case TF_UINT32:
            return "<u4";
        case TF_UINT64:
            return "<u8";
        case TF_BOOL:
            return "|b1";
        case TF_COMPLEX64:
            return "<c8";
        case TF_COMPLEX128:
            return "<c16";
        default:
            return "";
    }
}

std::string TypeName(const TF_Tensor* tensor) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(TF_TensorType(tensor)));
}

// The type of TensorFlow of a type of NumPy, without its byte order: "f8" is
// TF_DOUBLE. Throws std::invalid_argument for none.
TF_DataType TypeOfNpy(std::string_view type) {
    for (const TF_DataType each :
         {TF_FLOAT,
          TF_DOUBLE,
          TF_HALF,
          TF_INT8,
          TF_INT16,
          TF_INT32,
          TF_INT64,
          TF_UINT8,
          TF_UINT16,
          TF_UINT32,
          TF_UINT64,
          TF_BOOL,
          TF_COMPLEX64,
          TF_COMPLEX128}) {
        if (NpyType(each).substr(1) == type) {
            return each;
        }
    }
    throw std::invalid_argument("a type of NumPy TensorFlow has not: " + std::string(type));
}

// The value of `key` in the header of a .npy, a dict of Python:
// {'descr': '<f8', 'fortran_order': False, 'shape': (3,), }.
std::string HeaderValue(const std::string& header, const std::string& key) {
    const size_t at = header.find("'" + key + "':");
    if (at == std::string::npos) {
        throw std::invalid_argument("a .npy with no " + key);
    }
    size_t begin = header.find_first_not_of(' ', at + key.size() + 3);
    if (begin == std::string::npos) {
        throw std::invalid_argument("a .npy with no value of " + key);
    }
    size_t end = 0;
    if (header[begin] == '\'') {
        ++begin;
        end = header.find('\'', begin);
    } else if (header[begin] == '(') {
        ++begin;
        end = header.find(')', begin);
    } else {
        end = header.find_first_of(",}", begin);
    }
    if (end == std::string::npos) {
        throw std::invalid_argument("a .npy with a bad value of " + key);
    }
    return header.substr(begin, end - begin);
}

// The dimensions of a shape of Python: "3," gives {3}, "2, 3" {2, 3}, "" {}.
std::vector<int64_t> ShapeOf(const std::string& text) {
    std::vector<int64_t> dims;
    size_t start = 0;
    while (start < text.size()) {
        const size_t comma = std::min(text.find(',', start), text.size());
        const std::string part = text.substr(start, comma - start);
        if (part.find_first_not_of(' ') != std::string::npos) {
            dims.push_back(std::stoll(part));
        }
        start = comma + 1;
    }
    return dims;
}

int64_t Count(const std::vector<int64_t>& dims) {
    int64_t count = 1;
    for (const int64_t dim : dims) {
        count *= dim;
    }
    return count;
}

// A tensor of `type` and `dims` with room for its elements, not set.
Tensor Allocate(TF_DataType type, const std::vector<int64_t>& dims) {
    const size_t size = type == TF_STRING ? sizeof(TF_TString) : TF_DataTypeSize(type);
    return {
        TF_AllocateTensor(
            type,
            dims.data(),
            static_cast<int>(dims.size()),
            static_cast<size_t>(Count(dims)) * size
        ),
        TF_DeleteTensor
    };
}

// Sets the elements of `tensor` from `values` of a TensorProto: as many, or
// one for all. Whether there were such values.
template <typename T, typename Values>
bool FillFrom(TF_Tensor* tensor, const Values& values) {
    const int64_t count = TF_TensorElementCount(tensor);
    if (values.empty()) {
        return false;
    }
    if (values.size() != count && values.size() != 1) {
        throw std::invalid_argument(
            "a TensorProto of " + std::to_string(values.size()) + " values for " +
            std::to_string(count) + " elements"
        );
    }
    T* data = static_cast<T*>(TF_TensorData(tensor));
    for (int64_t i = 0; i < count; ++i) {
        data[i] = static_cast<T>(values[values.size() == 1 ? 0 : static_cast<int>(i)]);
    }
    return true;
}

} // namespace

bool IsFile(const std::string& path) {
    return path.ends_with(".npy") || path.ends_with(".pb");
}

std::string Npy(const TF_Tensor* tensor) {
    const std::string_view type = NpyType(TF_TensorType(tensor));
    if (type.empty()) {
        const std::string why = TF_TensorType(tensor) == TF_STRING
            ? ": its elements have no one size; .pb keeps it"
            : ": NumPy has no such type; .pb keeps it";
        throw std::invalid_argument("a tensor of " + TypeName(tensor) + " in .npy" + why);
    }
    // The shape as a tuple of Python: (), (3,), (2, 3).
    std::string shape = "(";
    const int dims = TF_NumDims(tensor);
    for (int d = 0; d < dims; ++d) {
        shape += std::to_string(TF_Dim(tensor, d));
        shape += dims == 1 ? "," : (d + 1 < dims ? ", " : "");
    }
    shape += ")";
    std::string header = "{'descr': '";
    header += type;
    header += "', 'fortran_order': False, 'shape': ";
    header += shape;
    header += ", }";
    // The magic, the version, the length of the header, the header: a size
    // of 64 bytes or more of them, the last byte a line feed.
    constexpr size_t kPrefix = 10;
    header.append(63 - (kPrefix + header.size()) % 64, ' ');
    header += '\n';
    std::string bytes = "\x93NUMPY\x01";
    bytes += '\0';
    bytes += static_cast<char>(header.size() & 0xff);
    bytes += static_cast<char>(header.size() >> 8);
    bytes += header;
    bytes.append(static_cast<const char*>(TF_TensorData(tensor)), TF_TensorByteSize(tensor));
    return bytes;
}

std::string Proto(const TF_Tensor* tensor) {
    tensorflow::TensorProto proto;
    proto.set_dtype(static_cast<tensorflow::DataType>(TF_TensorType(tensor)));
    for (int d = 0; d < TF_NumDims(tensor); ++d) {
        proto.mutable_tensor_shape()->add_dim()->set_size(TF_Dim(tensor, d));
    }
    if (TF_TensorType(tensor) == TF_STRING) {
        const auto* data = static_cast<const TF_TString*>(TF_TensorData(tensor));
        for (int64_t i = 0; i < TF_TensorElementCount(tensor); ++i) {
            proto.add_string_val(TF_StringGetDataPointer(&data[i]), TF_StringGetSize(&data[i]));
        }
    } else {
        proto.set_tensor_content(
            static_cast<const char*>(TF_TensorData(tensor)),
            TF_TensorByteSize(tensor)
        );
    }
    return proto.SerializeAsString();
}

void Save(const TF_Tensor* tensor, const std::string& path) {
    std::string bytes;
    if (path.ends_with(".npy")) {
        bytes = Npy(tensor);
    } else if (path.ends_with(".pb")) {
        bytes = Proto(tensor);
    } else {
        throw std::invalid_argument(path + ": not .npy nor .pb");
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (out) {
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    if (!out) {
        throw std::runtime_error(path + ": " + std::strerror(errno));
    }
}

Tensor FromNpy(const std::string& bytes) {
    constexpr std::string_view kMagic = "\x93NUMPY";
    if (!bytes.starts_with(kMagic) || bytes.size() < 10) {
        throw std::invalid_argument("not a file of NumPy");
    }
    const auto byte = [&bytes](size_t i) {
        return static_cast<size_t>(static_cast<uint8_t>(bytes[i]));
    };
    const size_t major = byte(6);
    size_t length = 0;
    size_t offset = 0;
    if (major == 1) {
        length = byte(8) | byte(9) << 8;
        offset = 10;
    } else if (major == 2 || major == 3) {
        length = byte(8) | byte(9) << 8 | byte(10) << 16 | byte(11) << 24;
        offset = 12;
    } else {
        throw std::invalid_argument("a file of NumPy of version " + std::to_string(major));
    }
    if (bytes.size() < offset + length) {
        throw std::invalid_argument("a file of NumPy cut in its header");
    }
    const std::string header = bytes.substr(offset, length);
    if (HeaderValue(header, "fortran_order") != "False") {
        throw std::invalid_argument(
            "a file of NumPy in the order of Fortran; np.ascontiguousarray"
        );
    }
    const std::string descr = HeaderValue(header, "descr");
    if (descr.empty() || std::string_view("<|=").find(descr[0]) == std::string_view::npos) {
        throw std::invalid_argument("a file of NumPy of type " + descr + ", not little-endian");
    }
    const TF_DataType type = TypeOfNpy(descr.substr(1));
    const std::vector<int64_t> dims = ShapeOf(HeaderValue(header, "shape"));
    Tensor tensor = Allocate(type, dims);
    const size_t size = TF_TensorByteSize(tensor.get());
    if (bytes.size() - offset - length != size) {
        throw std::invalid_argument(
            "a file of NumPy with " + std::to_string(bytes.size() - offset - length) +
            " bytes of elements for " + std::to_string(size)
        );
    }
    std::memcpy(TF_TensorData(tensor.get()), bytes.data() + offset + length, size);
    return tensor;
}

Tensor FromProto(const std::string& bytes) {
    tensorflow::TensorProto proto;
    if (!proto.ParseFromString(bytes)) {
        throw std::invalid_argument("not a TensorProto");
    }
    const auto type = static_cast<TF_DataType>(proto.dtype());
    std::vector<int64_t> dims;
    for (const auto& dim : proto.tensor_shape().dim()) {
        dims.push_back(dim.size());
    }
    if (type == TF_STRING) {
        Tensor tensor = Allocate(type, dims);
        auto* data = static_cast<TF_TString*>(TF_TensorData(tensor.get()));
        const int64_t count = TF_TensorElementCount(tensor.get());
        const auto& values = proto.string_val();
        if (values.size() != count && (values.size() != 1 || count <= 0)) {
            throw std::invalid_argument(
                "a TensorProto of " + std::to_string(values.size()) + " strings for " +
                std::to_string(count) + " elements"
            );
        }
        for (int64_t i = 0; i < count; ++i) {
            const std::string& value = values[values.size() == 1 ? 0 : static_cast<int>(i)];
            TF_StringInit(&data[i]);
            TF_StringCopy(&data[i], value.data(), value.size());
        }
        return tensor;
    }
    if (TF_DataTypeSize(type) == 0) {
        throw std::invalid_argument(
            "a TensorProto of " + tensorflow::DataTypeString(proto.dtype())
        );
    }
    Tensor tensor = Allocate(type, dims);
    const size_t size = TF_TensorByteSize(tensor.get());
    if (!proto.tensor_content().empty()) {
        if (proto.tensor_content().size() != size) {
            throw std::invalid_argument(
                "a TensorProto with " + std::to_string(proto.tensor_content().size()) +
                " bytes of elements for " + std::to_string(size)
            );
        }
        std::memcpy(TF_TensorData(tensor.get()), proto.tensor_content().data(), size);
        return tensor;
    }
    bool filled = false;
    switch (type) {
        case TF_FLOAT:
            filled = FillFrom<float>(tensor.get(), proto.float_val());
            break;
        case TF_DOUBLE:
            filled = FillFrom<double>(tensor.get(), proto.double_val());
            break;
        case TF_INT32:
            filled = FillFrom<int32_t>(tensor.get(), proto.int_val());
            break;
        case TF_INT64:
            filled = FillFrom<int64_t>(tensor.get(), proto.int64_val());
            break;
        case TF_BOOL:
            filled = FillFrom<bool>(tensor.get(), proto.bool_val());
            break;
        default:
            throw std::invalid_argument(
                "a TensorProto of " + tensorflow::DataTypeString(proto.dtype()) +
                " with no tensor_content"
            );
    }
    if (!filled && size > 0) {
        throw std::invalid_argument("a TensorProto with no values");
    }
    return tensor;
}

Tensor Load(const std::string& path) {
    if (!IsFile(path)) {
        throw std::invalid_argument(path + ": not .npy nor .pb");
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error(path + ": " + std::strerror(errno));
    }
    const std::string bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    try {
        return path.ends_with(".npy") ? FromNpy(bytes) : FromProto(bytes);
    } catch (const std::invalid_argument& error) {
        throw std::invalid_argument(path + ": " + error.what());
    }
}

} // namespace empiric::tensor
