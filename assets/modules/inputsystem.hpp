#include "base.hpp"
#include "../../src/runtime/include.hpp"

typedef vivianite::InputMethod InputMode;

class InputSystem : public Module {
private:
    vivianite::Input* i_ctx = nullptr;

public:
    void setup() {
        this->i_ctx = vivianite::get_input_ptr();
    }

    bool get_action(const std::string* action) {
        assert(this->i_ctx != nullptr);
        return i_ctx->get_action(*action);
    }

    float get_axis(const std::string* axis) {
        assert(this->i_ctx != nullptr);
        return i_ctx->get_axis(*axis);
    }

    void set_deadzone(float* val) {
        assert(this->i_ctx != nullptr);
        i_ctx->apply_deadzone(*val);
    }

    InputMode get_input_mode() {
        assert(this->i_ctx != nullptr);
        return i_ctx->input_method;
    }
};
