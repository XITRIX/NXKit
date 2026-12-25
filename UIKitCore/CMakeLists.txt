set_source_files_properties(lib/platforms/apple/ios/IOSTextInput.mm lib/platforms/apple/macos/MacTextOverlay.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
set_source_files_properties(lib/platforms/apple/ios/IOSWindowGeometry.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
set_source_files_properties(lib/platforms/apple/ios/IOSFrameDiagnostics.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")

add_library(UIKitCore
        include/UILayoutGuide.h
        include/UIStackView.h
        lib/UILayoutGuide.cpp
        lib/UIStackView.cpp
        include/UIBezierPath.h
        include/CAShapeLayer.h
        lib/CAShapeLayer.cpp
        include/CAGradientLayer.h
        lib/CAGradientLayer.cpp
        lib/UITextInput.cpp
        include/UITextInput.h
        lib/TextInputInternal.hpp
        lib/UITextField.cpp
        include/UITextField.h
        include/UIKeyInput.h
        include/UIPinchGestureRecognizer.h
        lib/UIPinchGestureRecognizer.cpp
        include/UIOffset.h
        include/UIBarPosition.h
        include/UIFont.h
        include/NSLineBreakStrategy.h
        include/UISearchControllerInterface.h
        lib/UICollectionView.cpp
        lib/UICollectionViewUpdates.cpp
        include/UICollectionView.h
        include/UICollectionViewCell.h
        include/UICollectionViewLayout.h
        include/UICollectionViewFlowLayout.h
        include/UICollectionViewDiffableDataSource.h
        include/NSDiffableDataSourceSectionSnapshot.h
        lib/tools/Logger.cpp
        lib/tools/IBTools.cpp
        lib/tools/Fatal.cpp
        lib/tools/Tools.cpp
        lib/CABasicAnimation.cpp
        lib/CABasicAnimationPrototype.cpp
        lib/CABlurLayer.cpp
        lib/LiveBlurGroup.cpp
        lib/CASpringAnimation.cpp
        lib/CASpringAnimationPrototype.cpp
        lib/CAMediaTimingFunction.cpp
        lib/FontResolution.cpp
        lib/FontTracking.hpp
        lib/TextRendering.hpp
        lib/CATextLayer.cpp
        lib/CATransaction.cpp
        lib/ContentsGravityTransformation.cpp
        lib/platforms/FramePacing.cpp
        lib/platforms/SkiaCtx.cpp
        lib/Application.cpp
        lib/BackdropEffect.cpp
        lib/BackdropPyramidLevel.cpp
        lib/BackdropShader.cpp
        lib/BackdropShader.hpp
        lib/RuntimeEffectFactory.cpp
        lib/BackdropSampling.hpp
        lib/CABackdropLayer.cpp
        include/CABackdropLayer.h
        include/UIKitCore.h
        include/NSDirectionalEdgeInsets.h
        include/NSAttributedString.h
        include/NSLineBreakMode.h
        include/UIImageSymbolConfiguration.h
        include/UIDeferredMenuElement.h
        include/UIMenu.h
        include/UIMenuDisplayPreferences.h
        include/UIMenuElement.h
        include/tools/DragSmoother.hpp
        include/UINavigationControllerInterface.h
        include/UITabBarControllerInterface.h
        lib/DispatchQueue.cpp
        lib/Timer.cpp
        lib/Geometry.cpp
        lib/IndexPath.cpp
        lib/CGImage.cpp
        lib/CADisplayLink.cpp
        lib/RenderPerformance.hpp
        lib/CALayer.cpp
        lib/LayerCornerGeometry.cpp
        lib/LayerCornerGeometry.hpp
        include/UICornerRadius.h
        include/UICornerConfiguration.h
        include/UIRectCorner.h
        include/UIRectEdge.h
        include/UIInteraction.h
        include/NSDirectionalRectEdge.h
        include/CALayerCornerCurve.h
        lib/LayerAnimationTimeline.hpp
        lib/LayerContentMask.hpp
        lib/LayerForegroundPortal.hpp
        lib/YGLayout.cpp
        include/UIBarButtonItem.h
        include/UIBarButtonItemGroup.h
        lib/UIBarButtonItem.cpp
        include/UINavigationItem.h
        lib/UINavigationItem.cpp
        lib/NavigationItemAccess.hpp
        lib/ViewAppearanceAccess.hpp
        lib/ViewCornerAccess.hpp
        lib/UIBarItem.cpp
        lib/UITabBarItem.cpp
        include/UIBarItem.h
        include/UITabBarItem.h
        include/UITabBarControllerMode.h
        lib/BarItemAccess.hpp
        lib/ViewControllerContainerAccess.hpp
        lib/UIAction.cpp
        lib/UIDeferredMenuElement.cpp
        lib/UIMenu.cpp
        lib/UIApplication.cpp
        lib/UIApplicationDelegateImpl.cpp
        lib/UIApplicationMain.cpp
        lib/UIBlurView.cpp
        lib/UIColor.cpp
        lib/UIControl.cpp
        lib/UIControlGestureRecognizer.cpp
        lib/UIEdgeInsets.cpp
        lib/UIEvent.cpp
        lib/UIHoverGestureRecognizer.cpp
        include/UIHoverGestureRecognizer.h
        lib/UIFocus.cpp
        lib/UIFocusAnimationCoordinator.cpp
        lib/UIFocusSystem.cpp
        lib/UIGestureRecognizer.cpp
        lib/UIImage.cpp
        lib/ImageMetadataAccess.hpp
        lib/PointerAppearance.hpp
        lib/UIImageView.cpp
        lib/UIKey.cpp
        lib/UILabel.cpp
        lib/UINib.cpp
        lib/UIPanGestureRecognizer.cpp
        lib/UIPress.cpp
        lib/UIPressesEvent.cpp
        lib/UIResponder.cpp
        lib/UIScrollView.cpp
        lib/ScrollViewContainerAccess.hpp
        include/UIScrollEdgeEffect.h
        lib/UIScrollEdgeEffect.cpp
        lib/UITapGestureRecognizer.cpp
        lib/UITextView.cpp
        lib/UITouch.cpp
        include/UIUserInterfaceSizeClass.h
        lib/UITraitCollection.cpp
        lib/UITraitEnvironment.cpp
        lib/UIView.cpp
        lib/UIViewInteractions.cpp
        lib/UIViewCorners.cpp
        lib/UIViewAnimationGroup.cpp
        lib/UIViewAnimationOptions.cpp
        lib/PreferredZoomTransition.cpp
        lib/UIViewController.cpp
        lib/ModalCurlTransition.cpp
        lib/ModalCurlTransition.hpp
        lib/UIViewControllerScroll.cpp
        lib/ViewControllerContentScrollAccess.hpp
        lib/UIPresentationController.cpp
        include/UIPopoverPresentationController.h
        lib/UIPopoverPresentationController.cpp
        lib/PresentationControllerFactory.hpp
        lib/PresentationViewAccess.hpp
        include/UISheetPresentationController.h
        lib/UISheetPresentationController.cpp
        lib/UIWindow.cpp
        lib/NXAffineTransform.cpp
        lib/NXTransform3D.cpp
        lib/NXData.cpp
        lib/UIScrollViewExtensions/DecelerationTimingParameters.cpp
        lib/UIScrollViewExtensions/RubberBand.cpp
        lib/UIScrollViewExtensions/SpringTimingParameters.cpp
        lib/UIScrollViewExtensions/TimerAnimation.cpp
        lib/SkTools/EventTracingPriv.cpp
        lib/SkTools/SkDebugfTracer.cpp
)

add_library(Xitrix::UIKitCore ALIAS UIKitCore)

# This adapter subclasses a type from Skia's RTTI-free private filter ABI.
set_source_files_properties(lib/BackdropPyramidLevel.cpp PROPERTIES COMPILE_OPTIONS
        "$<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-fno-rtti>")

target_include_directories(UIKitCore PUBLIC include PRIVATE lib)


if (APPLE)
    include(${CMAKE_CURRENT_LIST_DIR}/../cmake/NXKitMetalCache.cmake)
    nxkit_configure_metal_cache(UIKitCore "${CMAKE_CURRENT_LIST_DIR}/..")
    target_sources(UIKitCore PRIVATE
            lib/platforms/SkiaCtx_sdlBase.cpp
            lib/platforms/apple/AppleSystemFont.mm
            lib/platforms/apple/AppleSystemImage.mm
            lib/platforms/apple/AppleGlassPreference.mm
    )
    if (PLATFORM_DESKTOP)
        target_sources(UIKitCore PRIVATE
                lib/platforms/apple/macos/SkiaCtx_macos.mm
                lib/platforms/apple/macos/MacTextOverlay.mm
        )
    elseif (PLATFORM_IOS)
        target_link_libraries(UIKitCore PRIVATE "-framework ImageIO")
        target_sources(UIKitCore PRIVATE
                lib/platforms/apple/ios/SkiaCtx_ios.mm
                lib/platforms/apple/ios/IOSTextInput.mm
                lib/platforms/apple/ios/IOSWindowGeometry.mm
                lib/platforms/apple/ios/IOSWindowGeometry.hpp
                lib/platforms/apple/ios/IOSFrameDiagnostics.mm
        )
    endif ()
elseif (ANDROID)
    target_sources(UIKitCore PRIVATE
            lib/platforms/SkiaCtx_sdlBase.cpp
            lib/platforms/android/SkiaCtx_android.cpp
            lib/platforms/android/AndroidTextOverlay.cpp
            lib/platforms/android/AndroidPipelineCache.cpp
    )
    target_compile_definitions(UIKitCore PUBLIC PLATFORM_ANDROID)
elseif (PLATFORM_SWITCH)
    target_sources(UIKitCore PRIVATE
            lib/platforms/switch/SkiaCtx_switch.cpp
            lib/platforms/switch/SwitchTextOverlay.cpp
            lib/platforms/switch/SwitchPipelineCache.cpp
            lib/platforms/switch/SwitchPipelineCache.hpp
            lib/platforms/switch/SwitchCacheFormat.hpp
            lib/platforms/switch/SwitchCacheFile.hpp
            lib/platforms/switch/switch_wrapper.c
    )
endif ()

option(UIKITCORE_BUILD_TESTS "Build UIKitCore regression tests" OFF)
if (UIKITCORE_BUILD_TESTS)
    add_executable(UIKitCoreSheetPresentationTests tests/SheetPresentationTests.cpp)
    target_link_libraries(UIKitCoreSheetPresentationTests PRIVATE Xitrix::UIKitCore)
    add_test(NAME UIKitCoreSheetPresentationTests COMMAND UIKitCoreSheetPresentationTests)
    add_executable(UIKitCoreShapeGradientTests tests/ShapeGradientTests.cpp)
    target_link_libraries(UIKitCoreShapeGradientTests PRIVATE Xitrix::UIKitCore)
    add_test(NAME UIKitCoreShapeGradientTests COMMAND UIKitCoreShapeGradientTests)
    add_executable(UIKitCoreCollectionTests tests/CollectionViewTests.cpp)
    target_link_libraries(UIKitCoreCollectionTests PRIVATE Xitrix::UIKitCore)
    add_test(NAME UIKitCoreCollectionTests COMMAND UIKitCoreCollectionTests)
    add_executable(UIKitCoreHoverTests tests/UIHoverGestureRecognizerTests.cpp)
    target_link_libraries(UIKitCoreHoverTests PRIVATE Xitrix::UIKitCore)
    add_test(NAME UIKitCoreHoverTests COMMAND UIKitCoreHoverTests)
    add_executable(UIKitCoreLabelConfigurationTests tests/LabelConfigurationTests.cpp)
    target_link_libraries(UIKitCoreLabelConfigurationTests PRIVATE Xitrix::UIKitCore)
    add_test(NAME UIKitCoreLabelConfigurationTests COMMAND UIKitCoreLabelConfigurationTests)
    enable_testing()
    add_executable(NXKitRuntimeEffectFactoryTests tests/RuntimeEffectFactoryTests.cpp)
    target_include_directories(NXKitRuntimeEffectFactoryTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    target_link_libraries(NXKitRuntimeEffectFactoryTests PRIVATE UIKitCore)
    add_test(NAME NXKitRuntimeEffectFactoryTests COMMAND NXKitRuntimeEffectFactoryTests)
    add_executable(NXKitAndroidCacheFormatTests tests/AndroidCacheFormatTests.cpp)
    target_include_directories(NXKitAndroidCacheFormatTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    target_link_libraries(NXKitAndroidCacheFormatTests PRIVATE UIKitCore)
    add_test(NAME NXKitAndroidCacheFormatTests COMMAND NXKitAndroidCacheFormatTests)
    add_executable(NXKitAndroidWindowGeometryTests tests/AndroidWindowGeometryTests.cpp)
    target_include_directories(NXKitAndroidWindowGeometryTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    target_link_libraries(NXKitAndroidWindowGeometryTests PRIVATE UIKitCore)
    add_test(NAME NXKitAndroidWindowGeometryTests COMMAND NXKitAndroidWindowGeometryTests)
    add_executable(NXKitTouchDeliveryTests tests/TouchDeliveryTests.cpp)
    target_link_libraries(NXKitTouchDeliveryTests PRIVATE UIKitCore)
    add_test(NAME NXKitTouchDeliveryTests COMMAND NXKitTouchDeliveryTests)
    add_executable(NXKitControlTests tests/UIControlTests.cpp)
    target_link_libraries(NXKitControlTests PRIVATE UIKitCore)
    add_test(NAME NXKitControlTests COMMAND NXKitControlTests)
    add_executable(NXKitGestureFailureTests tests/GestureFailureTests.cpp)
    target_link_libraries(NXKitGestureFailureTests PRIVATE UIKitCore)
    add_test(NAME NXKitGestureFailureTests COMMAND NXKitGestureFailureTests)
    add_executable(NXKitScrollContentTouchTests tests/ScrollContentTouchTests.cpp)
    target_link_libraries(NXKitScrollContentTouchTests PRIVATE UIKitCore)
    add_test(NAME NXKitScrollContentTouchTests COMMAND NXKitScrollContentTouchTests)
    if(APPLE)
        add_executable(NXKitMetalPipelineDescriptionTests tests/MetalPipelineDescriptionTests.mm)
        target_include_directories(NXKitMetalPipelineDescriptionTests PRIVATE lib)
        target_compile_options(NXKitMetalPipelineDescriptionTests PRIVATE -fobjc-arc)
        target_link_libraries(NXKitMetalPipelineDescriptionTests PRIVATE "-framework Foundation" "-framework Metal")
        add_test(NAME NXKitMetalPipelineDescriptionTests COMMAND NXKitMetalPipelineDescriptionTests)
    endif()

    if(APPLE AND PLATFORM_DESKTOP)
        add_executable(NXKitAppleGlassPreferenceTests tests/AppleGlassPreferenceTests.mm)
        target_include_directories(NXKitAppleGlassPreferenceTests PRIVATE lib/platforms/apple)
        target_link_libraries(NXKitAppleGlassPreferenceTests PRIVATE UIKitCore)
        add_test(NAME NXKitAppleGlassPreferenceTests COMMAND NXKitAppleGlassPreferenceTests)
    endif()
    add_executable(NXKitFramePacingTests tests/FramePacingTests.cpp)
    target_link_libraries(NXKitFramePacingTests PRIVATE UIKitCore)
    add_test(NAME NXKitFramePacingTests COMMAND NXKitFramePacingTests)
    set_tests_properties(NXKitFramePacingTests PROPERTIES ENVIRONMENT "NXKIT_UNCAPPED=0")
    add_test(NAME NXKitUncappedFramePacingTests COMMAND NXKitFramePacingTests --uncapped)
    set_tests_properties(NXKitUncappedFramePacingTests PROPERTIES ENVIRONMENT "NXKIT_UNCAPPED=1")
    add_executable(NXKitContentScrollViewTests tests/ContentScrollViewTests.cpp)
    target_include_directories(NXKitContentScrollViewTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    target_link_libraries(NXKitContentScrollViewTests PRIVATE UIKitCore)
    add_test(NAME NXKitContentScrollViewTests COMMAND NXKitContentScrollViewTests)
    add_executable(NXKitLayerContentMaskTests tests/LayerContentMaskTests.cpp)
    target_include_directories(NXKitLayerContentMaskTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lib)
    target_link_libraries(NXKitLayerContentMaskTests PRIVATE UIKitCore)
    add_test(NAME NXKitLayerContentMaskTests COMMAND NXKitLayerContentMaskTests)
    add_executable(NXKitViewInteractionTests tests/UIViewInteractionTests.cpp)
    target_link_libraries(NXKitViewInteractionTests PRIVATE UIKitCore)
    add_test(NAME NXKitViewInteractionTests COMMAND NXKitViewInteractionTests)
    add_executable(NXKitCornerConfigurationTests tests/CornerConfigurationTests.cpp)
    target_link_libraries(NXKitCornerConfigurationTests PRIVATE UIKitCore)
    add_test(NAME NXKitCornerConfigurationTests COMMAND NXKitCornerConfigurationTests)
    add_executable(NXKitPressLifecycleTests tests/UIApplicationPressLifecycleTests.cpp)
    target_link_libraries(NXKitPressLifecycleTests PRIVATE UIKitCore)
    add_test(NAME NXKitPressLifecycleTests COMMAND NXKitPressLifecycleTests)
    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/lib)
    add_executable(NXKitSwitchCacheFormatTests tests/SwitchCacheFormatTests.cpp)
    add_test(NAME NXKitSwitchCacheFormatTests COMMAND NXKitSwitchCacheFormatTests)
    add_executable(NXKitSwitchCacheFileTests tests/SwitchCacheFileTests.cpp)
    add_test(NAME NXKitSwitchCacheFileTests COMMAND NXKitSwitchCacheFileTests)
    add_executable(UIKitCoreModuleBoundaryTests tests/ModuleBoundaryTests.cpp)
    target_link_libraries(UIKitCoreModuleBoundaryTests PRIVATE UIKitCore)
    add_test(NAME UIKitCoreModuleBoundaryTests COMMAND UIKitCoreModuleBoundaryTests)
    add_executable(NXKitLayoutPassTests tests/LayoutPassTests.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../UIKitCore/lib/UIApplicationMain.cpp)
    target_link_libraries(NXKitLayoutPassTests PRIVATE UIKitCore)
    add_test(NAME NXKitLayoutPassTests COMMAND NXKitLayoutPassTests)
    add_executable(NXKitRenderTraversalTests tests/RenderTraversalTests.cpp)
    target_link_libraries(NXKitRenderTraversalTests PRIVATE UIKitCore)
    add_test(NAME NXKitRenderTraversalTests COMMAND NXKitRenderTraversalTests)
    add_executable(NXKitLayerSamplingTests tests/LayerSamplingTests.cpp)
    target_link_libraries(NXKitLayerSamplingTests PRIVATE UIKitCore)
    add_test(NAME NXKitLayerSamplingTests COMMAND NXKitLayerSamplingTests)
    add_executable(NXKitScrollPhysicsTests tests/ScrollPhysicsTests.cpp)
    target_include_directories(NXKitScrollPhysicsTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../UIKitCore/lib)
    target_link_libraries(NXKitScrollPhysicsTests PRIVATE UIKitCore)
    add_test(NAME NXKitScrollPhysicsTests COMMAND NXKitScrollPhysicsTests)

    add_executable(NXKitScrollViewIndicatorTests
            tests/UIScrollViewIndicatorTests.cpp
    )
    target_link_libraries(NXKitScrollViewIndicatorTests PRIVATE UIKitCore)
    add_test(
            NAME NXKitScrollViewIndicatorTests
            COMMAND NXKitScrollViewIndicatorTests
    )

    add_executable(NXKitDispatchQueueTests tests/DispatchQueueTests.cpp)
    target_link_libraries(NXKitDispatchQueueTests PRIVATE UIKitCore)
    add_test(NAME NXKitDispatchQueueTests COMMAND NXKitDispatchQueueTests)
endif ()
