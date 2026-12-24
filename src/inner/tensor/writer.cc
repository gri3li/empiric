#include "inner/tensor/writer.h"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>

#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::tensor {

    bool Writer::IsFile(const std::string& path) {
        return path.ends_with(".npy") || path.ends_with(".pb");
    }

    std::string_view Writer::NpyType(TF_DataType type) {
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

    void Writer::Save(const TF_Tensor* tensor, const std::string& path) const {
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

    std::string Writer::Npy(const TF_Tensor* tensor) const {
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
        shape += ')';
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

    std::string Writer::Proto(const TF_Tensor* tensor) const {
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

    std::string Writer::TypeName(const TF_Tensor* tensor) {
        return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(TF_TensorType(tensor)));
    }

}
