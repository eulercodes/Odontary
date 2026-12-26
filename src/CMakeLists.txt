add_library(odontary_core STATIC
    domain/ImageRecord.cpp
    domain/Tooth.cpp
    domain/Geometry.cpp
    domain/Annotation.cpp
    domain/User.cpp
    domain/Workflow.cpp
    infrastructure/Hashing.cpp
    infrastructure/Database.cpp
    infrastructure/DicomReader.cpp
    infrastructure/ImageImporter.cpp
    infrastructure/AnnotationRepository.cpp
    infrastructure/ReviewRepository.cpp
    application/ProjectService.cpp
    application/AnnotationService.cpp
    application/ReviewService.cpp
)
target_include_directories(odontary_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(odontary_core PUBLIC Qt6::Core Qt6::Gui Qt6::Sql)
odontary_warnings(odontary_core)
if(ODONTARY_HAS_DCMTK)
    target_compile_definitions(odontary_core PUBLIC ODONTARY_WITH_DCMTK)
    target_include_directories(odontary_core SYSTEM PUBLIC ${DCMTK_INCLUDE_DIRS})
    target_link_libraries(odontary_core PUBLIC ${DCMTK_LIBRARIES})
endif()

add_library(odontary_ui STATIC
    presentation/Theme.cpp
    presentation/ImageViewer.cpp
    presentation/AboutDialog.cpp
    presentation/ImageAdjustments.cpp
    presentation/AnnotationBoxItem.cpp
    presentation/DentalChart.cpp
    presentation/AnnotationPanel.cpp
    presentation/AdjustmentsPanel.cpp
    presentation/ReviewPanel.cpp
    presentation/UsersDialog.cpp
    presentation/DisagreementsDialog.cpp
    presentation/MainWindow.cpp
)
target_link_libraries(odontary_ui PUBLIC odontary_core Qt6::Widgets)
odontary_warnings(odontary_ui)
