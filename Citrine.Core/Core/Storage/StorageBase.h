#pragma once

#include <type_traits>
#include <concepts>

namespace Citrine {

	class StorageBase {
	protected:

        template<typename = void>
        class ActionBase;

        template<>
        class ActionBase<void> {
        protected:

            struct Placeholder {};

            template<typename...>
            struct Traits;

            template<typename C, typename O, typename R>
            struct Traits<auto(C::*)(O&) const -> R> {

                using Args = void;
                using Result = R;
            };

            template<typename C, typename O, typename A, typename R>
            struct Traits<auto(C::*)(O&, A) const -> R> {

                using Args = A;
                using Result = R;
            };

            template<typename T>
            struct Traits<T> : Traits<decltype(&T::template Execute<Placeholder>)> {};
        };

        template<typename Derived>
        class ActionBase : protected ActionBase<> {
        public:

            template<typename O>
            ActionBase(O& obj) noexcept {

                static_cast<Derived&>(*this).Initialize(obj);
            }

            ActionBase(ActionBase const&) = delete;
            auto operator=(ActionBase const&) = delete;

            ActionBase(ActionBase&&) noexcept = default;

            template<std::same_as<Derived> Self = Derived, typename R = Traits<Self>::Result>
                requires (std::same_as<typename Traits<Self>::Args, void>)
            auto operator()(this std::type_identity_t<Self> const& self) -> R {

                auto func = reinterpret_cast<auto(*)(ActionBase const&) -> R>(self.func);

                return func(self);
            }

            template<std::same_as<Derived> Self = Derived, typename A = Traits<Self>::Args, typename R = Traits<Self>::Result>
                requires (!std::same_as<A, void>)
            auto operator()(this std::type_identity_t<Self> const& self, std::type_identity_t<A> args) -> R {

                auto func = reinterpret_cast<auto(*)(ActionBase const&, std::type_identity_t<A>) -> R>(self.func);

                return func(self, std::forward<A>(args));
            }

        private:

            template<std::same_as<Derived> Self = Derived, typename O, typename R = Traits<Self>::Result>
                requires (std::same_as<typename Traits<Self>::Args, void>)
            auto Initialize(this std::type_identity_t<Self>& self, O& obj) noexcept -> void {

                constexpr auto func = +[](ActionBase const& self) static -> R {

                    return static_cast<Self const&>(self).Execute(*const_cast<O*>(static_cast<O const*>(self.obj)));
                };

                self.obj = &obj;
                self.func = reinterpret_cast<void*>(func);
            }

            template<std::same_as<Derived> Self = Derived, typename O, typename A = Traits<Self>::Args, typename R = Traits<Self>::Result>
                requires (!std::same_as<A, void>)
            auto Initialize(this std::type_identity_t<Self>& self, O& obj) noexcept -> void {

                constexpr auto func = +[](ActionBase const& self, std::type_identity_t<A> args) static -> R {

                    return static_cast<Self const&>(self).Execute(*const_cast<O*>(static_cast<O const*>(self.obj)), std::forward<A>(args));
                };

                self.obj = &obj;
                self.func = reinterpret_cast<void*>(func);
            }

            void const* obj{ nullptr };
            void* func{ nullptr };
        };
	};
}