/* Copyright (c) Meta Platforms, Inc. and affiliates. */

#pragma once

// Loom's typed props for libraries: keys, values, transforms and prop lists. Each type wraps Loom's own and forwards
// inline, so using one costs what Loom's renderer pays; only the members declared here are API.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <folly/dynamic.h>
#include <react/renderer/loom/props/LoomProps.h>

namespace facebook::react::loom {

/** A prop's key id: fixed for React Native's props (`Key::`), assigned once per process for any other name. */
using PropKey = facebook::react::LoomPropKey;

/** The fixed key ids of React Native's props (`Key::Opacity`, `Key::Transform`, `Key::Width`, ...). */
namespace Key = facebook::react::LoomKey;

/** Key ids by name, and what Loom knows about a key. Any thread. */
class PropKeys {
 public:
  /** The id of `name`, registering it on first sight. Never 0. Look it up once and keep it. */
  static PropKey idOf(std::string_view name) {
    return facebook::react::LoomPropKeys::idOf(name);
  }
  /** The id of `name`, or 0 when nothing registered it (then no props can hold it). */
  static PropKey find(std::string_view name) {
    return facebook::react::LoomPropKeys::find(name);
  }
  static const std::string& nameOf(PropKey key) {
    return facebook::react::LoomPropKeys::nameOf(key);
  }
  /** True for a key whose changes only repaint (paint lanes: no layout, no new view). */
  static bool isRepaintOnly(PropKey key) {
    return facebook::react::LoomPropKeys::has(key, facebook::react::kLoomKeyPaintLane);
  }
  /** True for a key that changes layout. */
  static bool affectsLayout(PropKey key) {
    return facebook::react::LoomPropKeys::has(
        key, facebook::react::kLoomKeyLayoutShape | facebook::react::kLoomKeyYogaStyle);
  }
};

/** A contiguous run of `T`, valid as long as the value it came from. */
template <typename T>
struct Span {
  const T* data{nullptr};
  size_t size{0};
  const T* begin() const {
    return data;
  }
  const T* end() const {
    return data + size;
  }
  const T& operator[](size_t index) const {
    return data[index];
  }
  bool empty() const {
    return size == 0;
  }
};

/** One operation of a transform, in the form the JS value was written. */
struct TransformOp {
  enum class Op : uint8_t {
    Perspective,
    Rotate,
    RotateX,
    RotateY,
    RotateZ,
    Scale,
    ScaleX,
    ScaleY,
    TranslateX,
    TranslateY,
    SkewX,
    SkewY,
    Matrix,
  };
  enum class Unit : uint8_t { Number, Deg, Rad, Percent };
  Op op{Op::TranslateX};
  Unit unit{Unit::Number};
  /** For `Matrix`: the index of its matrix in `Transform::matrices()`. */
  uint16_t matrix{0};
  double value{0};

  /** The angle in radians, from the value and unit. */
  static double radians(const TransformOp& operation) {
    return facebook::react::LoomTransform::radians(
        reinterpret_cast<const facebook::react::LoomTransform::Operation&>(operation));
  }
};

class PropValue;

/** A transform value: its operations, read in place. */
class Transform {
 public:
  Span<TransformOp> operations() const {
    return {reinterpret_cast<const TransformOp*>(transform_->operations.data()), transform_->operations.size()};
  }
  /** The 16 numbers of each `Matrix` operation's matrix (a row-major 4x4). */
  Span<double> matrix(uint16_t index) const {
    const auto& matrix = transform_->matrices.at(index);
    return {matrix.data(), matrix.size()};
  }
  /** Translate, scale and rotate (Z) only, all numbers: a view can set these directly. */
  bool isSimple2D() const {
    return transform_->isSimple2D();
  }
  /** No operation changes anything. */
  bool isIdentity() const {
    return transform_->isIdentity();
  }

 private:
  friend class PropValue;
  explicit Transform(const facebook::react::LoomTransform* transform) : transform_(transform) {}
  const facebook::react::LoomTransform* transform_;
};

/**
 * A prop value: null, a boolean, a number, a string, an object, an array or a transform. Scalars are inline and the
 * rest are shared and immutable, so copying a value never copies its contents. Any thread.
 */
class PropValue {
 public:
  enum class Kind : uint8_t { Null, Bool, Number, String, Object, Array, Transform };

  PropValue() noexcept = default;
  /* implicit */ PropValue(std::nullptr_t) noexcept {}
  /* implicit */ PropValue(bool value) noexcept : value_(value) {}
  /* implicit */ PropValue(int value) noexcept : value_(value) {}
  /* implicit */ PropValue(int64_t value) noexcept : value_(value) {}
  /* implicit */ PropValue(double value) noexcept : value_(value) {}
  /* implicit */ PropValue(float value) noexcept : value_(static_cast<double>(value)) {}
  /* implicit */ PropValue(std::string_view value) : value_(value) {}
  /* implicit */ PropValue(const char* value) : value_(value) {}
  /* implicit */ PropValue(const std::string& value) : value_(value) {}
  /* implicit */ PropValue(std::string&& value) : value_(std::move(value)) {}

  /** An object with these members, in order. */
  static PropValue object(std::vector<std::pair<std::string, PropValue>> members) {
    auto* object = new facebook::react::LoomObject();
    object->items.reserve(members.size());
    for (auto& [name, value] : members) {
      object->items.emplace_back(std::move(name), std::move(value.value_));
    }
    return PropValue(facebook::react::LoomValue::adopt(object));
  }
  /** An array of these items. */
  static PropValue array(std::vector<PropValue> items) {
    auto* array = new facebook::react::LoomArray();
    array->items.reserve(items.size());
    for (auto& item : items) {
      array->items.push_back(std::move(item.value_));
    }
    return PropValue(facebook::react::LoomValue::adopt(array));
  }
  /** A transform of these operations; `matrices` holds the 16 numbers of each `Matrix` operation, by its `matrix`. */
  static PropValue transform(const std::vector<TransformOp>& operations, std::vector<std::vector<double>> matrices = {}) {
    auto* transform = new facebook::react::LoomTransform();
    transform->operations.reserve(operations.size());
    for (const auto& operation : operations) {
      transform->operations.push_back(
          reinterpret_cast<const facebook::react::LoomTransform::Operation&>(operation));
    }
    transform->matrices = std::move(matrices);
    return PropValue(facebook::react::LoomValue::adopt(transform));
  }
  /**
   * The transform an array value describes (`[{translateX: 10}, {rotate: '45deg'}]`), as props hold it; `value` itself
   * when it is not an array or has an operation a transform does not represent.
   */
  static PropValue transformFrom(const PropValue& value) {
    const auto* array = value.value_.array();
    auto* transform = array != nullptr ? facebook::react::LoomTransform::parse(*array) : nullptr;
    return transform != nullptr ? PropValue(facebook::react::LoomValue::adopt(transform)) : value;
  }
  /** From React Native's form; a `transform` array becomes a transform when `transformKey`. */
  static PropValue fromDynamic(const folly::dynamic& value, bool transformKey = false) {
    return PropValue(facebook::react::LoomValue::fromDynamic(value, transformKey));
  }
  folly::dynamic toDynamic() const {
    return value_.toDynamic();
  }

  Kind kind() const {
    using T = facebook::react::LoomValue::Type;
    switch (value_.type()) {
      case T::Null:
        return Kind::Null;
      case T::Bool:
        return Kind::Bool;
      case T::Int:
      case T::Double:
        return Kind::Number;
      case T::String:
        return Kind::String;
      case T::Object:
        return Kind::Object;
      case T::Array:
        return Kind::Array;
      case T::Transform:
        return Kind::Transform;
    }
    return Kind::Null;
  }
  bool isNull() const {
    return value_.isNull();
  }
  bool isBool() const {
    return value_.isBool();
  }
  bool isNumber() const {
    return value_.isNumber();
  }
  /** A number written as an integer. */
  bool isInteger() const {
    return value_.isInt();
  }
  bool isString() const {
    return value_.isString();
  }
  bool isObject() const {
    return value_.isObject();
  }
  bool isArray() const {
    return value_.isArray();
  }
  bool isTransform() const {
    return value_.isTransform();
  }

  /** False for a non-boolean. */
  bool asBool() const {
    return value_.isBool() && value_.asBool();
  }
  /** 0 for a non-number. */
  double asNumber() const {
    return value_.isNumber() ? value_.asDouble() : 0;
  }
  /** 0 for a non-number; a fraction is truncated. */
  int64_t asInt() const {
    return value_.isNumber() ? value_.asInt() : 0;
  }
  /** Empty for a non-string. */
  const std::string& asString() const {
    return value_.getString();
  }
  /** The transform of a transform value; for any other its operations are empty. */
  Transform asTransform() const {
    static const facebook::react::LoomTransform empty;
    const auto* transform = value_.transform();
    return Transform(transform != nullptr ? transform : &empty);
  }

  /** A member of an object, or null. */
  const PropValue* get(std::string_view name) const {
    return reinterpret_cast<const PropValue*>(value_.get(name));
  }
  /** The items of an array or the members of an object (0 for anything else). */
  size_t size() const {
    if (const auto* array = value_.array()) {
      return array->items.size();
    }
    if (const auto* object = value_.object()) {
      return object->items.size();
    }
    return 0;
  }
  /** An array's item, or a null value out of range. */
  const PropValue& at(size_t index) const {
    static const PropValue null;
    const auto* array = value_.array();
    return array != nullptr && index < array->items.size() ? reinterpret_cast<const PropValue&>(array->items[index])
                                                          : null;
  }
  /** An object's member by position, in the order it was written. */
  std::string_view memberName(size_t index) const {
    const auto* object = value_.object();
    return object != nullptr && index < object->items.size() ? std::string_view(object->items[index].first)
                                                            : std::string_view();
  }
  const PropValue& memberValue(size_t index) const {
    static const PropValue null;
    const auto* object = value_.object();
    return object != nullptr && index < object->items.size()
        ? reinterpret_cast<const PropValue&>(object->items[index].second)
        : null;
  }

  /** Same value: numbers compare by value however they were written. */
  bool operator==(const PropValue& other) const {
    return value_ == other.value_;
  }
  bool operator!=(const PropValue& other) const {
    return value_ != other.value_;
  }
  /** The same shared object (the cheap test before `==`). */
  bool identical(const PropValue& other) const {
    return value_.identical(other.value_);
  }

  /** Loom's own value (for Loom's code; not API). */
  const facebook::react::LoomValue& internalValue() const {
    return value_;
  }
  explicit PropValue(facebook::react::LoomValue value) noexcept : value_(std::move(value)) {}

 private:
  friend class Props;
  friend class ObjectBuilder;
  friend class ArrayBuilder;
  static facebook::react::LoomValue internal(PropValue&& value) noexcept {
    return std::move(value.value_);
  }
  facebook::react::LoomValue value_;
};

static_assert(sizeof(PropValue) == sizeof(facebook::react::LoomValue), "PropValue wraps LoomValue exactly");

/** Builds an object value in place: no copy of its members. */
class ObjectBuilder {
 public:
  ObjectBuilder() = default;
  ~ObjectBuilder() {
    delete object_;
  }
  ObjectBuilder(const ObjectBuilder&) = delete;
  ObjectBuilder& operator=(const ObjectBuilder&) = delete;
  /** Starts from `value`'s members (an object value), to change some of them. */
  explicit ObjectBuilder(const PropValue& value) : ObjectBuilder() {
    if (const auto* object = value.internalValue().object()) {
      ensure().items = object->items;
    }
  }
  void reserve(size_t count) {
    ensure().items.reserve(count);
  }
  /** Sets a member: a name already there keeps its position. */
  void set(std::string_view name, PropValue value) {
    for (auto& item : ensure().items) {
      if (item.first == name) {
        item.second = PropValue::internal(std::move(value));
        return;
      }
    }
    object_->items.emplace_back(std::string(name), PropValue::internal(std::move(value)));
  }
  /** Removes a member; false when there was none. */
  bool erase(std::string_view name) {
    auto& items = ensure().items;
    for (auto it = items.begin(); it != items.end(); ++it) {
      if (it->first == name) {
        items.erase(it);
        return true;
      }
    }
    return false;
  }
  /** The value; the builder is empty afterwards. */
  PropValue build() {
    auto* object = &ensure();
    object_ = nullptr;
    return PropValue(facebook::react::LoomValue::adopt(object));
  }

 private:
  facebook::react::LoomObject& ensure() {
    if (object_ == nullptr) {
      object_ = new facebook::react::LoomObject();
    }
    return *object_;
  }
  facebook::react::LoomObject* object_{nullptr};
};

/** Builds an array value in place. */
class ArrayBuilder {
 public:
  ArrayBuilder() = default;
  ~ArrayBuilder() {
    delete array_;
  }
  ArrayBuilder(const ArrayBuilder&) = delete;
  ArrayBuilder& operator=(const ArrayBuilder&) = delete;
  void reserve(size_t count) {
    ensure().items.reserve(count);
  }
  void push(PropValue value) {
    ensure().items.push_back(PropValue::internal(std::move(value)));
  }
  size_t size() const {
    return array_ != nullptr ? array_->items.size() : 0;
  }
  PropValue build() {
    auto* array = &ensure();
    array_ = nullptr;
    return PropValue(facebook::react::LoomValue::adopt(array));
  }

 private:
  facebook::react::LoomArray& ensure() {
    if (array_ == nullptr) {
      array_ = new facebook::react::LoomArray();
    }
    return *array_;
  }
  facebook::react::LoomArray* array_{nullptr};
};
static_assert(sizeof(TransformOp) == sizeof(facebook::react::LoomTransform::Operation), "TransformOp mirrors Operation");

/** One entry of `Props`. */
struct PropEntry {
  PropKey key;
  PropValue value;
};

static_assert(sizeof(PropEntry) == sizeof(facebook::react::LoomPropEntry), "PropEntry mirrors LoomPropEntry");

/**
 * A list of (key, value), sorted by key, shared and copy-on-write: copying one costs a reference count, and the first
 * write through a copy that someone else also holds copies the list. A null value is kept: it resets the prop.
 * `style` is never nested: its keys are top-level (`hoisted`).
 */
class Props {
 public:
  Props() noexcept = default;

  bool empty() const {
    return props_.empty();
  }
  size_t size() const {
    return props_.size();
  }
  const PropEntry* begin() const {
    return reinterpret_cast<const PropEntry*>(props_.begin());
  }
  const PropEntry* end() const {
    return reinterpret_cast<const PropEntry*>(props_.end());
  }
  const PropValue* get(PropKey key) const {
    return reinterpret_cast<const PropValue*>(props_.get(key));
  }
  /** By name: an unregistered name is simply absent. */
  const PropValue* get(std::string_view name) const {
    return reinterpret_cast<const PropValue*>(props_.get(name));
  }
  bool contains(PropKey key) const {
    return props_.contains(key);
  }
  void set(PropKey key, PropValue value) {
    props_.set(key, std::move(value.value_));
  }
  void set(std::string_view name, PropValue value) {
    set(PropKeys::idOf(name), std::move(value));
  }
  bool erase(PropKey key) {
    return props_.erase(key);
  }
  void clear() {
    props_.clear();
  }
  void reserve(size_t count) {
    props_.reserve(count);
  }
  /** Sets every entry of `patch` here, nulls included. */
  void merge(const Props& patch) {
    props_.merge(patch.props_);
  }
  /**
   * Makes this hold `source`'s values; with the same keys, numbers and transforms of the same shape are written in
   * place (no allocation). For values rewritten every frame.
   */
  void assignValues(const Props& source) {
    props_.assignValues(source.props_);
  }
  /** Rewrites the value of the entry at `index` in place (copying the list first if it is shared). */
  void setValueAt(size_t index, PropValue value) {
    auto& entries = props_.mutableEntries();
    if (index < entries.size()) {
      entries[index].value = std::move(value.value_);
    }
  }
  /**
   * Sets the entry at `index` to a transform of `operations`. A transform there with as many operations that no one
   * else holds is rewritten in place (no allocation): what a driver that writes a transform every frame uses.
   */
  void setTransformAt(size_t index, Span<TransformOp> operations) {
    auto& entries = props_.mutableEntries();
    if (index >= entries.size()) {
      return;
    }
    auto& value = entries[index].value;
    if (auto* transform = value.uniqueTransform();
        transform != nullptr && transform->operations.size() == operations.size && transform->matrices.empty()) {
      for (size_t i = 0; i < operations.size; ++i) {
        transform->operations[i] =
            reinterpret_cast<const facebook::react::LoomTransform::Operation&>(operations[i]);
      }
      return;
    }
    value = PropValue::internal(PropValue::transform(std::vector<TransformOp>(operations.begin(), operations.end())));
  }
  bool operator==(const Props& other) const {
    return props_ == other.props_;
  }
  bool operator!=(const Props& other) const {
    return props_ != other.props_;
  }
  /** The same shared list. */
  bool sharesWith(const Props& other) const {
    return props_.sharesWith(other.props_);
  }

  folly::dynamic toDynamic() const {
    return props_.toDynamic();
  }
  /** From a props object, with a nested `style` merged into the top level, its keys winning. */
  static Props hoisted(const folly::dynamic& object) {
    return Props(facebook::react::LoomProps::hoisted(object));
  }

  /** Loom's own list (for Loom's code; not API). */
  const facebook::react::LoomProps& internalProps() const {
    return props_;
  }
  facebook::react::LoomProps& internalProps() {
    return props_;
  }
  explicit Props(facebook::react::LoomProps props) noexcept : props_(std::move(props)) {}

 private:
  facebook::react::LoomProps props_;
};

} // namespace facebook::react::loom
