#pragma once

#include <mutex>

#include <manapicore/ManapiErrors.hpp>
#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/mem/ManapiSlice.hpp>
#include <manapicore/mem/ManapiBuffer.hpp>
#include <manapicore/rt/ManapiChain.hpp>

namespace manapi {
    struct object_pool_data_t;

    class pooled_base {
    public:
        pooled_base ();

        pooled_base (void *p);

        virtual ~pooled_base ();

        pooled_base (pooled_base &&n) MANAPICORE_NOEXCEPT;

        pooled_base& operator= (pooled_base &&n) MANAPICORE_NOEXCEPT;

        operator bool() const MANAPICORE_NOEXCEPT {
            return !!this->object;
        }
    protected:
        void *object;
    };

    template<typename T>
    class pooled : public pooled_base {
    public:
        pooled () : pooled_base() {}

        ~pooled() override;

        pooled (pooled &&n) MANAPICORE_NOEXCEPT = default;

        pooled &operator=(pooled &&n) MANAPICORE_NOEXCEPT = default;

        T *operator->() {
            return this->object;
        }

        T &operator*() {
            return *this->object;
        }

        T *release () {
            return std::exchange(this->object, nullptr);
        }
    };

    class allocator {
        std::shared_ptr<object_pool_data_t> data;
    public:
        typedef std::unique_ptr<manapi::slice> item;

        allocator();

        ~allocator();

        //manapi::slice slice (std::size_t min, std::size_t max);

        manapi::status_or<manapi::slice> slice (std::size_t suggested);

        manapi::status_or<manapi::buffer> buffer (std::size_t min, std::size_t max);

        manapi::status_or<manapi::buffer> buffer (std::size_t suggested);

        manapi::buffer buffer (void *pointer, std::size_t suggested);

        void free (void *ptr, std::size_t size) MANAPICORE_NOEXCEPT;

        void clear ();

        static int mem_type (std::size_t size) MANAPICORE_NOEXCEPT;

        static constexpr std::size_t area_size () { return 4096; }

        template<typename T, typename ...Args>
        pooled<T> get (Args&&...args) {
            auto b = this->buffer (sizeof (T)).unwrap();
            auto const p = new(b.data()) T (std::forward<decltype(args)>(args)...);
            b.release(); return pooled<T> (p);
        }
    };

    template<typename T>
    manapi::pooled<T>::~pooled() {
        manapi::rt::allocator()->free(this->object, sizeof (T));
    }
}
