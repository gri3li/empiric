#include "inner/events/reader.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>

#include "tensorflow/core/framework/tensor.h"
#include "tensorflow/core/lib/io/record_reader.h"
#include "tensorflow/core/platform/env.h"
#include "tensorflow/core/util/event.pb.h"

namespace empiric::inner::events {

    namespace fs = std::filesystem;

    std::vector<Tag> Reader::Read(const fs::path& logdir) const {
        std::vector<fs::path> files;
        std::error_code error;
        for (auto it = fs::recursive_directory_iterator(logdir, error);
             !error && it != fs::recursive_directory_iterator();
             it.increment(error)) {
            if (it->is_regular_file(error) &&
                it->path().filename().string().find("tfevents") != std::string::npos) {
                files.push_back(it->path());
            }
        }
        if (error) {
            throw std::runtime_error(logdir.string() + ": " + error.message());
        }
        std::sort(files.begin(), files.end());
        std::map<Key, Reading> tags;
        for (const fs::path& file : files) {
            const fs::path dir = file.parent_path().lexically_relative(logdir);
            ReadFile(file, dir.empty() ? "." : dir.string(), tags);
        }
        std::vector<Tag> all;
        all.reserve(tags.size());
        for (auto& [key, reading] : tags) {
            all.push_back(std::move(reading.tag));
        }

        return all;
    }

    bool Reader::ScalarOf(const tensorflow::TensorProto& proto, double& value, bool& single) {
        tensorflow::Tensor tensor;
        if (!tensor.FromProto(proto) || tensor.NumElements() != 1) {
            return false;
        }
        switch (tensor.dtype()) {
            case tensorflow::DT_FLOAT:
                value = tensor.flat<float>()(0);
                single = true;

                return true;
            case tensorflow::DT_DOUBLE:
                value = tensor.flat<double>()(0);

                return true;
            case tensorflow::DT_INT32:
                value = tensor.flat<int32_t>()(0);

                return true;
            case tensorflow::DT_INT64:
                value = static_cast<double>(tensor.flat<int64_t>()(0));

                return true;
            default:
                return false;
        }
    }

    void Reader::Add(
        std::map<Key, Reading>& tags,
        const Key& key,
        const std::string& kind,
        int64_t step,
        const double* value,
        bool single
    ) {
        auto [it, made] = tags.try_emplace(key);
        Reading& reading = it->second;
        Tag& tag = reading.tag;
        if (made) {
            tag.run = key.first;
            tag.tag = key.second;
            tag.from = step;
            tag.to = step;
            tag.min = std::numeric_limits<double>::quiet_NaN();
            tag.max = std::numeric_limits<double>::quiet_NaN();
        } else if (step < reading.step) {
            ++tag.disorder;
        }
        // A plugin told once, in the metadata of the first point, stays.
        if (tag.kind.empty() || tag.kind == "tensors") {
            tag.kind = kind;
        }
        ++tag.points;
        reading.steps.insert(step);
        tag.steps = static_cast<int64_t>(reading.steps.size());
        tag.from = std::min(tag.from, step);
        tag.to = std::max(tag.to, step);
        reading.step = step;
        if (value != nullptr) {
            tag.scalar = true;
            tag.single = single;
            tag.last = *value;
            if (!std::isnan(*value)) {
                tag.min = std::isnan(tag.min) ? *value : std::min(tag.min, *value);
                tag.max = std::isnan(tag.max) ? *value : std::max(tag.max, *value);
            }
        }
    }

    std::string Reader::KindOf(const tensorflow::Summary::Value& value) {
        const std::string& plugin = value.metadata().plugin_data().plugin_name();
        if (!plugin.empty()) {
            return plugin;
        }
        switch (value.value_case()) {
            case tensorflow::Summary::Value::kSimpleValue:
                return "scalars";
            case tensorflow::Summary::Value::kHisto:
                return "histograms";
            case tensorflow::Summary::Value::kImage:
                return "images";
            case tensorflow::Summary::Value::kAudio:
                return "audio";
            default:
                return "tensors";
        }
    }

    void Reader::ReadFile(
        const fs::path& path,
        const std::string& run,
        std::map<Key, Reading>& tags
    ) {
        std::unique_ptr<tensorflow::RandomAccessFile> file;
        if (const auto status = tensorflow::Env::Default()->NewRandomAccessFile(
                path.string(),
                &file
            );
            !status.ok()) {
            throw std::runtime_error(path.string() + ": " + std::string(status.message()));
        }
        tensorflow::io::SequentialRecordReader reader(file.get());
        tensorflow::tstring record;
        while (true) {
            const auto status = reader.ReadRecord(&record);
            if (absl::IsOutOfRange(status) || absl::IsDataLoss(status)) {
                break; // the end, or a record still being written
            }
            if (!status.ok()) {
                throw std::runtime_error(path.string() + ": " + std::string(status.message()));
            }
            tensorflow::Event event;
            if (!event.ParseFromArray(record.data(), static_cast<int>(record.size()))) {
                throw std::runtime_error(path.string() + ": a record that is not an Event");
            }
            if (!event.graph_def().empty()) {
                Add(tags, {run, ""}, "graph", event.step(), nullptr, false);
            }
            for (const tensorflow::Summary::Value& value : event.summary().value()) {
                const std::string kind = KindOf(value);
                double number = 0;
                bool single = false;
                bool scalar = false;
                if (value.value_case() == tensorflow::Summary::Value::kSimpleValue) {
                    number = value.simple_value();
                    single = true;
                    scalar = true;
                } else if (value.value_case() == tensorflow::Summary::Value::kTensor) {
                    const auto it = tags.find({run, value.tag()});
                    const bool scalars = kind == "scalars" ||
                        (it != tags.end() && it->second.tag.kind == "scalars");
                    scalar = scalars && ScalarOf(value.tensor(), number, single);
                }
                Add(tags,
                    {run, value.tag()},
                    kind,
                    event.step(),
                    scalar ? &number : nullptr,
                    single);
            }
        }
    }

}
