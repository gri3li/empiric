// A custom op for the tests of --op-library: EmpiricTestTimesTwo(x) = 2 * x, of
// floats. make builds it, times_two.so, and op_library of lib/lib.sh gives it to a test.

#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/framework/op_kernel.h"
#include "tensorflow/core/framework/shape_inference.h"

REGISTER_OP("EmpiricTestTimesTwo")
    .Input("x: float")
    .Output("y: float")
    .SetShapeFn([](tensorflow::shape_inference::InferenceContext* context) {
        context->set_output(0, context->input(0));

        return absl::OkStatus();
    });

class TimesTwoOp : public tensorflow::OpKernel {
  public:
    using tensorflow::OpKernel::OpKernel;

    void Compute(tensorflow::OpKernelContext* context) override {
        const tensorflow::Tensor& x = context->input(0);
        tensorflow::Tensor* y = nullptr;
        OP_REQUIRES_OK(context, context->allocate_output(0, x.shape(), &y));
        for (long i = 0; i < x.NumElements(); ++i) {
            y->flat<float>()(i) = 2 * x.flat<float>()(i);
        }
    }
};

REGISTER_KERNEL_BUILDER(
    Name("EmpiricTestTimesTwo").Device(tensorflow::DEVICE_CPU),
    TimesTwoOp
);
