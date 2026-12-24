#include "inner/tensor/reader.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "inner/tensor/writer.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/tensor_shape.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::tensor {

    Tensor Reader::Load(const std::string& path) const {
        if (!Writer::IsFile(path)) {
            throw std::invalid_argument(path + ": not .npy nor .pb");
        }
        std::ifstream in(path, std::ios::binary);
        if (!in) {
            throw std::runtime_error(path + ": " + std::strerror(errno));
        }
        const std::string bytes{
            std::istreambuf_iterator<char>(in),
            std::istreambuf_iterator<char>()
        };
        try {
            return path.ends_with(".npy") ? FromNpy(bytes) : FromProto(bytes);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(path + ": " + error.what());
        }
    }

    Tensor Reader::FromNpy(const std::string& bytes) const {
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

    Tensor Reader::FromProto(const std::string& bytes) const {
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

    TF_DataType Reader::TypeOfNpy(std::string_view type) {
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
            if (Writer::NpyType(each).substr(1) == type) {
                return each;
            }
        }
        throw std::invalid_argument("a type of NumPy TensorFlow has not: " + std::string(type));
    }

    std::string Reader::HeaderValue(const std::string& header, const std::string& key) {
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

    std::vector<int64_t> Reader::ShapeOf(const std::string& text) {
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

    int64_t Reader::Count(const std::vector<int64_t>& dims) {
        int64_t count = 1;
        for (const int64_t dim : dims) {
            count *= dim;
        }

        return count;
    }

    Tensor Reader::Allocate(TF_DataType type, const std::vector<int64_t>& dims) {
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

    template <typename T, typename Values>
    bool Reader::FillFrom(TF_Tensor* tensor, const Values& values) {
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

}
