import 'dart:io';
import 'dart:math' as math;

import 'package:file_picker/file_picker.dart';
import 'package:flutter/foundation.dart';

import 'attachment_files_ohos.dart';

/// Why a picked file could not reach the importer.
enum ImportFileProblem {
  /// The system could not hand it over: unreadable, empty or refused.
  unreadable,

  /// Bigger than the import this call allows.
  tooLarge,
}

/// A pick that failed before the importer saw the file itself.
///
/// Each import maps this to its own wording: a pack says 太大了 for
/// [ImportFileProblem.tooLarge] and 打不开 for anything else.
class ImportFileException implements Exception {
  const ImportFileException(this.problem, [this.nativeProblem]);

  final ImportFileProblem problem;

  /// The native `problem` code, for diagnostics only.
  final String? nativeProblem;

  @override
  String toString() =>
      'ImportFileException(${problem.name}${nativeProblem == null ? '' : ': $nativeProblem'})';
}

// `FILE_BYTES`, `TOTAL_BYTES` and `IMAGE_BYTES` in AttachmentFileStore.ets: the
// channel refuses an out-of-range request instead of copying, so a larger
// importer budget is clamped here rather than passed on.
const _ohosTotalBytes = 400 * 1024 * 1024;
const _ohosImageBytes = 20 * 1024 * 1024;

/// The most the channel will copy out in one request. An import without a
/// smaller ceiling of its own passes this and lets its validator judge the
/// contents, which is what an unfiltered pick would do anyway.
const importPickMaxBytes = 200 * 1024 * 1024;

/// Copies the file the person picks into the file [target] makes and returns it; null
/// when they cancelled.
///
/// [target] is a function, not a File, so the two paths keep their natural order: on
/// Android and iOS the picker runs first and the temporary directory is only touched once
/// a file was really handed over (nothing to clean up, and a picker failure costs no
/// directory lookup); on HarmonyOS the channel needs somewhere to copy to, so [target] is
/// asked for a path first. [maxBytes] is the caller's own ceiling.
///
/// HarmonyOS reads through `dsh/attachment-files` instead of file_picker: the pinned fork
/// hands back a document URI, which is not a path a reader can open
/// (docs/design/harmonyos/attachment-files.md). Chat attachments already take that
/// channel; imports used to ask the fork directly, so on a phone the pick arrived as an
/// unreadable URI and every import failed at the first read.
///
/// [allowedExtensions] narrows the system picker where it can be narrowed; the channel
/// only offers whole files, so its result is validated by the importer itself, exactly as
/// an unfiltered pick would be.
Future<File?> copyPickedImportFile({
  required Future<File> Function() target,
  int maxBytes = importPickMaxBytes,
  bool? ohos,
  List<String>? allowedExtensions,
}) async {
  final native = ohos ?? (!kIsWeb && Platform.operatingSystem == 'ohos');
  if (!native) {
    final picked = allowedExtensions == null
        ? await FilePicker.pickFile()
        : await FilePicker.pickFile(type: FileType.custom, allowedExtensions: allowedExtensions);
    if (picked == null) return null;
    final file = await target();
    final sink = file.openWrite();
    try {
      await sink.addStream(picked.readAsByteStream());
    } finally {
      await sink.close();
    }
    return file;
  }
  final file = await target();
  return const OhosAttachmentFiles().consume<File?>(
    limit: 1,
    maxFileBytes: math.min(maxBytes, importPickMaxBytes),
    maxTotalBytes: math.min(maxBytes, _ohosTotalBytes),
    maxImageBytes: _ohosImageBytes,
    allowEmpty: false,
    use: (entries) async {
      // The system picker came back with nothing: the person cancelled.
      if (entries.isEmpty) return null;
      final problem = entries.first.problem;
      if (problem != null) {
        throw ImportFileException(
          problem.endsWith('_too_large') ? ImportFileProblem.tooLarge : ImportFileProblem.unreadable,
          problem,
        );
      }
      final sink = file.openWrite();
      try {
        await sink.addStream(entries.first.readAsByteStream());
      } finally {
        await sink.close();
      }
      return file;
    },
  );
}