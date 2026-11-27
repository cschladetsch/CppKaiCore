#pragma once

#include <KAI/Core/Config/Base.h>
#include <KAI/Core/Memory/IAllocator.h>
#include <KAI/Core/Object/ClassBase.h>
#include <KAI/Core/Object/Object.h>
#include <KAI/Core/Object/PropertyBase.h>
#include <KAI/Core/Pointer.h>
#include <KAI/Core/SourceMap.h>
#include <KAI/Core/Type/Traits.h>
#include <KAI/UnfuckWin32.h>

#include <set>
#include <unordered_map>

KAI_BEGIN

class Tree;

template <class T> Pointer<ClassBase const*> NewClass(Registry& r, const Label& name);

struct Registry {
   public:
#ifdef KAI_BOOST_UNORDERED_REGISTRY
       using Instances = std::unordered_map<Handle, StorageBase*, HashHandle>;
#elifdef KAI_HASH_TABLE_REGISTRY
       typedef std::hash_map<Handle, StorageBase*, HashHandle> Instances;
#else
    typedef std::map<Handle, StorageBase *> Instances;
#endif
       using Classes = std::vector<const ClassBase*>;
       using Handles = HandleSet;
       using DeathRow = HandleSet;
       using RetainedObjects = HandleSet;
       using VectorHandles = std::vector<Handle>;
       using ColoredSet = std::set<Handle>;

       // _pools of objects indexed by type number
       using Pools = std::vector<std::vector<StorageBase*>>;

       /// A number in range [0..100)
       using Percentage = int;

       using Roots = std::list<Object>;
       Roots roots;

   private:
    friend struct StorageBase;
    ColoredSet white_;  /// condemned set. may be referenced by objects in the
                        /// white_ or grey_ sets
    ColoredSet grey_;   /// may or may not have refernces to objects in the
                        /// white_, black_ or grey_ sets
    ColoredSet black_;  /// has no references to objects in the white_ set

    Classes classes_;
    Instances instances_;
    Handles retained_;
    DeathRow deathRow_;
    Handle nextHandle_{0};
    std::unordered_map<Handle, std::shared_ptr<const SourceMap>, HashHandle> sourceMaps_;
    Tree *tree_{nullptr};
    RetainedObjects retainedObjects_;
    Pools pools_;
    std::shared_ptr<memory::IAllocator> allocator_;
    bool ownsAllocator_{false};

    // Track handles that couldn't be properly deleted
    std::vector<Handle> failedDeletions_;

    // Backup tracing collector for garbage cycles.
    //
    // TriColor() keeps colours up to date eagerly from container add/remove
    // events: an object goes white only when no black container still holds
    // it. That never fires for a detached cycle, because every member is
    // still held by another (black) member. The cycle trace is an incremental
    // reachability walk from the roots that runs alongside TriColor() and
    // reclaims objects the walk did not reach.
    bool cycleTraceActive_{false};
    Handle cycleTraceLimit_{0};             // newer handles are exempt
    std::vector<Handle> cycleTraceQueue_;
    ColoredSet cycleTraced_;
    std::unordered_map<Handle, std::vector<Handle>, HashHandle> cycleTraceEdges_;

    void BeginCycleTrace();
    void FinishCycleTrace();

public:
    Registry();
    Registry(std::shared_ptr<memory::IAllocator>);
    ~Registry();

    [[nodiscard]] memory::IAllocator& GetMemorySystem() const
    {
        return *allocator_;
    }

    template <class T>
    Pointer<ClassBase const *> AddClass() {
        return NewClass<T>(*this, Label(String(Type::Traits<T>::Name())));
    }

    template <class T> Pointer<ClassBase const*> AddClass(const Label& n)
    {
        return NewClass<T>(*this, n);
    }

    template <class T>
    Object New() {
        const ClassBase *klass = GetClass(Type::Traits<T>::Number);
        if (klass == nullptr) {
            KAI_THROW_0(UnknownClass<T>);
        }
        return NewFromClass(klass);
    }

    template <class T>
    Object New(const T &value) {
        Pointer<T> pointer = New<T>();
        *pointer = value;
        return pointer;
    }

    static Object New(const Object &object) { return object; }

    template <class T>
    Object NewRetained() {
        Object retained = New<T>();
        retained.SetManaged(false);
        retained.SetBlack();
        retainedObjects_.insert(retained.GetHandle());
        return retained;
    }

    template <class T>
    Storage<T> *NewStorage() {
        const ClassBase *klass = GetClass(Type::Traits<T>::Number);
        if (klass == nullptr) {
            KAI_THROW_0(UnknownClass<T>);
        }
        Object q = NewFromClass(klass);
        return static_cast<Storage<T>*>(q.GetBasePtr());
    }

    template <class T>
    const ClassBase *GetClass() {
        return GetClass(Type::Traits<T>::Number);
    }

    [[nodiscard]] RetainedObjects const& GetRetainedObjects() const
    {
        return retainedObjects_;
    }
    void PruneRetained();
    const ClassBase *GetClass(Type::Number);
    const ClassBase *GetClass(const Label &);
    [[nodiscard]] StorageBase* GetStorageBase(Handle) const;

    [[nodiscard]] Object GetObject(Handle) const;
    [[nodiscard]] bool ContainsHandle(Handle handle) const
    {
        return instances_.contains(handle);
    }

    /// Where the entries of the code array `code` came from in their source,
    /// for reporting the line and column of a runtime error. Kept until that
    /// array is destroyed.
    void SetSourceMap(Handle code, std::shared_ptr<const SourceMap> map) {
        if (map) sourceMaps_[code] = std::move(map);
        else sourceMaps_.erase(code);
    }
    [[nodiscard]] std::shared_ptr<const SourceMap> GetSourceMap(Handle code) const {
        const auto found = sourceMaps_.find(code);
        return found == sourceMaps_.end() ? nullptr : found->second;
    }

    template <class T>
    Pointer<T> GetPointer(Handle handle) const {
        return GetObject(handle);
    }

    template <class T>
    Pointer<const T> GetConstPointer(Handle handle) const {
        return GetObject(handle);
    }

    void Delete(Handle);
    void Delete(Object const &);

    void AddClass(const ClassBase* k);

    template <class T>
    void FreeResources(T *p) {
        allocator_->DeAllocate(p);
    }

    template <class T> Storage<T>* CloneStorage(const Object& q)
    {
        KAI_NOT_IMPLEMENTED();
    }

    Pointer<ClassBase const *> AddClass(Type::Number, ClassBase const *);
    void Clear();
    void ClearInstances();
    [[nodiscard]] const Instances& GetInstances() const
    {
        return instances_;
    }
    [[nodiscard]] const Classes& GetClasses() const
    {
        return classes_;
    }
    [[nodiscard]] Percentage CalcMemoryUsage() const;
    [[nodiscard]] Percentage CalcMemoryFragmentationPercentage() const;
    void DefragmentMemory();
    [[nodiscard]] Tree* GetTree() const
    {
        return tree_;
    }

    // Check if this registry instance is valid and operational
    [[nodiscard]] bool IsValid() const;
    void SetTree(Tree &);
    bool Pin(Handle);
    bool Unpin(Handle);
    bool Pin(const Object& q)
    {
        return Pin(q.GetHandle());
    }
    bool Unpin(const Object& q)
    {
        return Unpin(q.GetHandle());
    }

    Object NewFromTypeNumber(Type::Number typeNumber);
    Object NewFromClassName(const char* classnameStr);
    Object NewFromClass(const ClassBase *klass);

    void AddRoot(Object const &root);
    void TriColor();
    void ReleaseWhite();
    void Mark(Object root);
    void Sweep();
    void MarkAndSweep(Object root);
    void MarkSweepAndDestroy(Object root);
    void GarbageCollect(Object root);
    void MarkAll(StorageBase &root, bool marked) const;
    void DestroyObject(Handle, bool force = false);
    void GarbageCollect();
    bool SetColor(StorageBase &, ObjectColor::Color);
    [[nodiscard]] bool OnDeathRow(Handle) const;

    // Advance the cycle trace by at most `budget` objects. Returns true when
    // this call completed a full trace (and reclaimed what it found).
    bool StepCycleTrace(int budget);
    // Run a complete cycle trace now, finishing any trace in progress.
    void CollectCycles();
    // Write barrier: called whenever `container` gains a reference to
    // `child`, so an in-progress trace cannot miss an object linked behind
    // its frontier.
    void CycleTraceBarrier(Handle container, Handle child);
    // A root added while a trace is in progress.
    void CycleTraceRoot(Handle root);
    [[nodiscard]] bool IsCycleTraceActive() const { return cycleTraceActive_; }

    int gcTraceLevel{};
    void SetGCTraceLevel(int);

    // Get a list of handles that failed deletion
    [[nodiscard]] const std::vector<Handle>& GetFailedDeletions() const
    {
        return failedDeletions_;
    }

    // Clear the list of failed deletions
    void ClearFailedDeletions() {
        failedDeletions_.clear();
    }

#ifdef KAI_DEBUG_REGISTRY
    void DeleteRetained();
    void UpdateProcesses(float time_delta);

    typedef std::set<Type::Number> ObservedTypes;
    typedef std::set<Handle> Observed;
    ObservedTypes observed_types;
    Observed observed;

    bool IsWatching(Object const &Q) const { return IsWatching(Q.GetHandle()); }
    bool IsWatching(Handle) const;
    void WatchObject(Handle handle, bool = true);
    void WatchObject(Object const &Q, bool W = true) {
        WatchObject(Q.GetHandle(), W);
    }
    void WatchAllObjects();
    void WatchNoObjects() { observed.clear(); }
    void StopWatchingObject(Handle handle) { WatchObject(handle, false); }
    bool IsWatchingObject(Object const &object) const {
        return IsWatchingObject(object.GetHandle());
    }
    bool IsWatchingObject(Handle handle) const {
        return observed.find(handle) != observed.end();
    }

    void WatchAllTypes();
    void WatchNoTypes();
    template <class T>
    void WatchType(bool watch = true) {
        WatchType(Type::Traits<T>::Number, watch);
    }
    void WatchType(Type::Number N, bool = true);
    void StopWatchingType(Type::Number N) { WatchType(N, false); }
    bool IsWatchingType(Type::Number N) const {
        return observed_types.find(N) != observed_types.end();
    }

    void TraceGCCounts() const;
    void TraceGrey() const;
    void TraceWhite() const;

    void TraceSet(Registry::ColoredSet const &set, const char *name_) const;
    void TraceTriColor() const;
    /// @endgroup debugging
    String Trace() const;
#endif

   private:
    void Construct();

    void NominateAll();
    void DestroyNominated();
    [[nodiscard]] int GetDeathrowSize() const
    {
        return static_cast<int>(deathRow_.size());
    }
};

template <class T> Storage<T>* NewStorage(Registry& r)
{
    return r.NewStorage<T>();
}

#ifdef KAI_DEBUG_REGISTRY
#define KAI_REGISTRY_TRACE(Q)                \
    do {                                     \
        if (!Q.GetRegistry()) {              \
            KAI_TRACE() << "Empty registry"; \
        } else {                             \
            Q.GetRegistry().TraceObject(Q)
#define KAI_DEBUG_WATCH_OBJECT(object) \
    if (object) object.GetRegistry()->WatchObject(object)
#else
#define KAI_DEBUG_WATCH_OBJECT(object) KAI_UNUSED_1(object)
#endif

template <class T>
void SetProperty(Object const &owner, Label const &name, T const &value) {
    SetPropertyValue(owner, name, owner.GetRegistry()->New(value));
}

KAI_END

#include "KAI/Core/Object/Reflected.h"
