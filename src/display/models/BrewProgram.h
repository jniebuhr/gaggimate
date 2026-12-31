#pragma once

#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <vector>

// Prefix JSON expressions compile once at profile load. Evaluation is a bounded
// stack walk: no heap, recursion, loops in the language, or access to device I/O.
namespace brew_program {
struct Inputs {
    float baseFlow, pressureLimit, temperature;
    float outflow, pumpFlow, pressure, weight, pumped, retention;
    float phaseWeight, phasePumped, phaseSeconds, shotSeconds, firstDrop;
    float targetWeight, targetShotSeconds;
};

struct Input {
    const char *name;
    float Inputs::*member;
};
inline constexpr Input inputs[] = {{"baseFlow", &Inputs::baseFlow},
                                   {"pressureLimit", &Inputs::pressureLimit},
                                   {"temperature", &Inputs::temperature},
                                   {"outflow", &Inputs::outflow},
                                   {"pumpFlow", &Inputs::pumpFlow},
                                   {"pressure", &Inputs::pressure},
                                   {"weight", &Inputs::weight},
                                   {"pumped", &Inputs::pumped},
                                   {"retention", &Inputs::retention},
                                   {"phaseWeight", &Inputs::phaseWeight},
                                   {"phasePumped", &Inputs::phasePumped},
                                   {"phaseSeconds", &Inputs::phaseSeconds},
                                   {"shotSeconds", &Inputs::shotSeconds},
                                   {"firstDrop", &Inputs::firstDrop},
                                   {"targetWeight", &Inputs::targetWeight},
                                   {"targetShotSeconds", &Inputs::targetShotSeconds}};

enum class Op : uint8_t { Add, Sub, Mul, Min, Max, Less, Greater, Select, Variable, Literal };
inline constexpr const char *operators[] = {"+", "-", "*", "min", "max", "<", ">", "if"};
inline unsigned arity(Op op) { return op == Op::Select ? 3 : 2; }

class Expression {
  public:
    bool empty() const { return code.empty(); }
    bool compile(JsonVariantConst value) {
        code.clear();
        if (append(value, 0))
            return true;
        code.clear();
        return false;
    }

    float evaluate(const Inputs &in, float fallback) const {
        if (empty())
            return fallback;
        float stack[maxNodes];
        unsigned n = 0;
        for (const auto &token : code) {
            if (token.op == Op::Literal) {
                stack[n++] = token.value;
            } else if (token.op == Op::Variable) {
                stack[n++] = in.*(inputs[token.index].member);
            } else {
                const float b = stack[--n];
                const float a = stack[--n];
                float result;
                switch (token.op) {
                case Op::Add:
                    result = a + b;
                    break;
                case Op::Sub:
                    result = a - b;
                    break;
                case Op::Mul:
                    result = a * b;
                    break;
                case Op::Min:
                    result = std::min(a, b);
                    break;
                case Op::Max:
                    result = std::max(a, b);
                    break;
                case Op::Less:
                    result = a < b;
                    break;
                case Op::Greater:
                    result = a > b;
                    break;
                case Op::Select:
                    result = stack[--n] != 0.0f ? a : b;
                    break;
                default:
                    return NAN;
                }
                stack[n++] = result;
            }
            if (!std::isfinite(stack[n - 1]))
                return NAN;
        }
        return stack[0];
    }

    void write(JsonVariant dest) const {
        if (empty())
            return;
        size_t end = code.size();
        writeNode(dest, end);
    }

  private:
    static constexpr size_t maxNodes = 31;
    struct Token {
        Op op;
        uint8_t index = 0;
        float value = 0;
    };
    std::vector<Token> code;

    bool append(JsonVariantConst node, unsigned depth) {
        Token token{Op::Literal};
        if (node.is<float>()) {
            token.value = node.as<float>();
            if (!std::isfinite(token.value) || std::abs(token.value) > 10000)
                return false;
        } else if (node.is<const char *>()) {
            const auto name = node.as<JsonString>();
            size_t i = 0;
            while (i < std::size(inputs) && (name.size() != strlen(inputs[i].name) || strcmp(name.c_str(), inputs[i].name)))
                ++i;
            if (i == std::size(inputs))
                return false;
            token = {Op::Variable, static_cast<uint8_t>(i)};
        } else {
            const auto args = node.as<JsonArrayConst>();
            if (depth >= 4 || !args[0].is<const char *>())
                return false;
            const auto name = args[0].as<JsonString>();
            size_t i = 0;
            while (i < std::size(operators) && (name.size() != strlen(operators[i]) || strcmp(name.c_str(), operators[i])))
                ++i;
            if (i == std::size(operators))
                return false;
            token.op = static_cast<Op>(i);
            if (args.size() != 1 + arity(token.op))
                return false;
            for (size_t j = 1; j < args.size(); ++j)
                if (!append(args[j], depth + 1))
                    return false;
        }
        if (code.size() >= maxNodes)
            return false;
        code.push_back(token);
        return true;
    }

    void writeNode(JsonVariant dest, size_t &end) const {
        const Token &t = code[--end];
        if (t.op == Op::Literal)
            dest.set(t.value);
        else if (t.op == Op::Variable)
            dest.set(inputs[t.index].name);
        else {
            auto args = dest.to<JsonArray>();
            args.add(operators[static_cast<size_t>(t.op)]);
            for (unsigned i = 0; i < arity(t.op); ++i)
                args.add<JsonVariant>();
            for (unsigned i = arity(t.op); i > 0; --i)
                writeNode(args[i], end);
        }
    }
};

struct Program {
    Expression flow, pressureLimit, temperature, exitWhen;

    bool empty() const { return flow.empty() && pressureLimit.empty() && temperature.empty() && exitWhen.empty(); }

    bool parse(JsonObjectConst obj) {
        if (obj.isNull() || obj.size() == 0)
            return false;
        for (JsonPairConst field : obj) {
            const auto key = field.key();
            Expression *expr = nullptr;
            if (key == "flow")
                expr = &flow;
            else if (key == "pressureLimit")
                expr = &pressureLimit;
            else if (key == "temperature")
                expr = &temperature;
            else if (key == "exitWhen")
                expr = &exitWhen;
            if (!expr || !expr->compile(field.value()))
                return false;
        }
        return true;
    }

    void write(JsonObject obj) const {
        if (!flow.empty())
            flow.write(obj["flow"].to<JsonVariant>());
        if (!pressureLimit.empty())
            pressureLimit.write(obj["pressureLimit"].to<JsonVariant>());
        if (!temperature.empty())
            temperature.write(obj["temperature"].to<JsonVariant>());
        if (!exitWhen.empty())
            exitWhen.write(obj["exitWhen"].to<JsonVariant>());
    }
};
} // namespace brew_program
