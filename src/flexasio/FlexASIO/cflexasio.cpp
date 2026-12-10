#include "cflexasio.h"

#include "control_panel.h"
#include "flexasio.h"
#include "flexasio.rc.h"
#include "flexasio_h.h"
#include "log.h"

#include <atlbase.h>
#include <atlcom.h>
#include <dechamps_ASIOUtil/asio.h>
#include <dechamps_ASIOUtil/asiosdk/iasiodrv.h>
#include <dechamps_cpputil/exception.h>

#include <cstdlib>
#include <string_view>

// Provide a definition for the ::CFlexASIO class declaration that the MIDL compiler generated.
// The actual implementation is in a derived class in an anonymous namespace, as it should be.
//
// Note: ASIO doesn't use COM properly, and doesn't define a proper interface.
// Instead, it uses the CLSID to create an instance and then blindfully casts it to IASIO, giving the finger to QueryInterface() and to sensible COM design in general.
// Of course, since this is a blind cast, the order of inheritance below becomes critical: if IASIO is not first, the cast is likely to produce a wrong vtable offset, crashing the whole thing. What a nice design.
class CFlexASIO : public IASIO, public IFlexASIO
{
};

namespace flexasio
{
    namespace
    {

        class CFlexASIO : public ::CFlexASIO,
                          public CComObjectRootEx<CComMultiThreadModel>,
                          public CComCoClass<CFlexASIO, &__uuidof(::CFlexASIO)>
        {
            BEGIN_COM_MAP(CFlexASIO)
            COM_INTERFACE_ENTRY(IFlexASIO)

            // To add insult to injury, ASIO mistakes the CLSID for an IID when calling CoCreateInstance(). Yuck.
            COM_INTERFACE_ENTRY(::CFlexASIO)

            // IASIO doesn't have an IID (see above), which is why it doesn't appear here.
            END_COM_MAP()

            DECLARE_REGISTRY_RESOURCEID(IDR_FLEXASIO)

        public:
            explicit CFlexASIO() noexcept
            {
                Enter("CFlexASIO()", [] {});
            }
            ~CFlexASIO() noexcept
            {
                Enter("~CFlexASIO()", [] {});
            }

            // IASIO implementation

            ASIOBool init(void* sysHandle) noexcept final
            {
                return (Enter("init()", [&] {
                            if (flexASIO.has_value())
                            {
                                throw ASIOException(ASE_InvalidMode, "init() called more than once");
                            }
                            flexASIO.emplace(sysHandle);
                        }) == ASE_OK)
                           ? ASIOTrue
                           : ASIOFalse;
            }
            void getDriverName(char* name) noexcept final
            {
                Enter("getDriverName()", [&] {
                    strcpy_s(name, 32U, "FlexASIO");
                });
            }
            ASIOInt32 getDriverVersion() noexcept final
            {
                Enter("getDriverVersion()", [] {});
                return 0;
            }
            void getErrorMessage(char* string) noexcept final
            {
                Enter("getErrorMessage()", [&] {
                    std::string_view error(lastError);
                    constexpr auto maxSize{ 123U };
                    if (error.size() > maxSize)
                    {
                        error.remove_suffix(error.size() - maxSize);
                    }
                    std::copy(error.begin(), error.end(), string);
                    string[error.size()] = '\0';
                });
            }
            ASIOError getClockSources(ASIOClockSource* clocks, ASIOInt32* numSources) noexcept final;
            ASIOError setClockSource(ASIOInt32 reference) noexcept final;
            ASIOError getBufferSize(ASIOInt32* minSize, ASIOInt32* maxSize, ASIOInt32* preferredSize, ASIOInt32* granularity) noexcept final
            {
                return EnterWithMethod("getBufferSize()", &FlexASIO::GetBufferSize, minSize, maxSize, preferredSize, granularity);
            }

            ASIOError getChannels(ASIOInt32* numInputChannels, ASIOInt32* numOutputChannels) noexcept final
            {
                return EnterWithMethod("getChannels()", &FlexASIO::GetChannels, numInputChannels, numOutputChannels);
            }
            ASIOError getChannelInfo(ASIOChannelInfo* info) noexcept final
            {
                return EnterWithMethod("getChannelInfo()", &FlexASIO::GetChannelInfo, info);
            }
            ASIOError canSampleRate(ASIOSampleRate sampleRate) noexcept final
            {
                bool result{};
                const auto error = EnterInitialized("canSampleRate()", [&] {
                    result = flexASIO->CanSampleRate(sampleRate);
                });
                if (error != ASE_OK)
                {
                    return error;
                }
                return result ? ASE_OK : ASE_NoClock;
            }
            ASIOError setSampleRate(ASIOSampleRate sampleRate) noexcept final
            {
                return EnterWithMethod("setSampleRate()", &FlexASIO::SetSampleRate, sampleRate);
            }
            ASIOError getSampleRate(ASIOSampleRate* sampleRate) noexcept final
            {
                return EnterWithMethod("getSampleRate()", &FlexASIO::GetSampleRate, sampleRate);
            }

            ASIOError createBuffers(ASIOBufferInfo* bufferInfos, ASIOInt32 numChannels, ASIOInt32 bufferSize, ASIOCallbacks* callbacks) noexcept final
            {
                return EnterWithMethod("createBuffers()", &FlexASIO::CreateBuffers, bufferInfos, numChannels, bufferSize, callbacks);
            }
            ASIOError disposeBuffers() noexcept final
            {
                return EnterWithMethod("disposeBuffers()", &FlexASIO::DisposeBuffers);
            }
            ASIOError getLatencies(ASIOInt32* inputLatency, ASIOInt32* outputLatency) noexcept final
            {
                return EnterWithMethod("getLatencies()", &FlexASIO::GetLatencies, inputLatency, outputLatency);
            }

            ASIOError start() noexcept final
            {
                return EnterWithMethod("start()", &FlexASIO::Start);
            }
            ASIOError stop() noexcept final
            {
                return EnterWithMethod("stop()", &FlexASIO::Stop);
            }
            ASIOError getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp) noexcept final
            {
                return EnterWithMethod("getSamplePosition()", &FlexASIO::GetSamplePosition, sPos, tStamp);
            }

            ASIOError controlPanel() noexcept final
            {
                return Enter("controlPanel()", [&] {
                    if (!flexASIO.has_value())
                    {
                        OpenControlPanel(nullptr); // https://github.com/dechamps/FlexASIO/issues/184
                    }
                    flexASIO->ControlPanel();
                });
            }
            ASIOError future(ASIOInt32 selector, [[maybe_unused]] void* params) noexcept final
            {
                return Enter("future()", [&] {
                    Log() << "Requested future selector: " << ::dechamps_ASIOUtil::GetASIOFutureSelectorString(selector);
                    throw ASIOException(ASE_InvalidParameter, "future() is not supported");
                });
            }

            ASIOError outputReady() noexcept final
            {
                return EnterWithMethod("outputReady()", &FlexASIO::OutputReady);
            }

        private:
            std::string lastError;
            std::optional<FlexASIO> flexASIO;

            template <typename Functor>
            ASIOError Enter(std::string_view context, Functor functor);
            template <typename Functor>
            ASIOError EnterInitialized(std::string_view context, Functor functor);
            template <typename Method, typename... Args>
            ASIOError EnterWithMethod(std::string_view context, Method method, Args&&... args);
        };

        template <typename Functor>
        ASIOError CFlexASIO::Enter(std::string_view context, Functor functor)
        {
            if (IsLoggingEnabled())
            {
                Log() << "--- ENTERING CONTEXT: " << context << " on " << this;
            }
            ASIOError result{};
            try
            {
                functor();
                result = ASE_OK;
            }
            catch (const ASIOException& exception)
            {
                lastError = exception.what();
                result = exception.GetASIOError();
            }
            catch (const std::exception& exception)
            {
                lastError = ::dechamps_cpputil::GetNestedExceptionMessage(exception);
                result = ASE_HWMalfunction;
            }
            catch (...)
            {
                lastError = "unknown exception";
                result = ASE_HWMalfunction;
            }
            if (result == ASE_OK)
            {
                if (IsLoggingEnabled())
                {
                    Log() << "--- EXITING CONTEXT: " << context << " [OK]";
                }
            }
            else
            {
                if (IsLoggingEnabled())
                {
                    Log() << "--- EXITING CONTEXT: " << context << " (" << ::dechamps_ASIOUtil::GetASIOErrorString(result) << " " << lastError << ")";
                }
            }
            return result;
        }

        template <typename Functor>
        ASIOError CFlexASIO::EnterInitialized(std::string_view context, Functor functor)
        {
            return Enter(context, [&] {
                if (!flexASIO.has_value())
                {
                    throw ASIOException(ASE_InvalidMode, std::string("entered ") + std::string(context) + " but uninitialized state");
                }
                functor();
            });
        }

        template <typename Method, typename... Args>
        ASIOError CFlexASIO::EnterWithMethod(std::string_view context, Method method, Args&&... args)
        {
            return EnterInitialized(context, [&] { return ((*flexASIO).*method)(std::forward<Args>(args)...); });
        }

        ASIOError CFlexASIO::getClockSources(ASIOClockSource* clocks, ASIOInt32* numSources) noexcept
        {
            return Enter("getClockSources()", [&] {
                if ((!clocks) || (!numSources) || (*numSources < 1))
                {
                    throw ASIOException(ASE_InvalidParameter, "invalid parameters to getClockSources()");
                }

                clocks->index = 0;
                clocks->associatedChannel = -1;
                clocks->associatedGroup = -1;
                clocks->isCurrentSource = ASIOTrue;
                strcpy_s(clocks->name, 32U, "Internal");
                *numSources = 1;
            });
        }

        ASIOError CFlexASIO::setClockSource(ASIOInt32 reference) noexcept
        {
            return Enter("setClockSource()", [&] {
                Log() << "reference = " << reference;
                if (reference != 0)
                {
                    throw ASIOException(ASE_InvalidParameter, "setClockSource() parameter out of bounds");
                }
            });
        }

    }

    // clang-cl rejects __declspec(selectany) on objects in an anonymous namespace
    // because they do not have external linkage. ATL's object map entry has to
    // live in flexasio:: so the linker can see it.
    OBJECT_ENTRY_AUTO(__uuidof(::CFlexASIO), CFlexASIO);
}

IASIO* CreateFlexASIO()
{
    ::CFlexASIO* flexASIO = nullptr;
    if (::flexasio::CFlexASIO::CreateInstance(&flexASIO) != S_OK)
    {
        std::abort();
    }
    if (flexASIO == nullptr)
    {
        std::abort();
    }
    return flexASIO;
}

void ReleaseFlexASIO(IASIO* const iASIO)
{
    if (iASIO == nullptr)
    {
        std::abort();
    }
    iASIO->Release();
}
