import 'dart:io';

import 'package:dsh_app/state/attachment_files_ohos.dart';
import 'package:dsh_app/state/import_file.dart';
import 'package:flutter/services.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  TestWidgetsFlutterBinding.ensureInitialized();
  final messenger = TestDefaultBinaryMessengerBinding.instance.defaultBinaryMessenger;
  const forkChannel = MethodChannel('miguelruivo.flutter.plugins.filepicker');
  late Directory root;
  late List<Map<String, Object?>> reply;
  late List<MethodCall> calls;
  var forkCalls = 0;

  Future<void> picked(String name, List<int> bytes) async {
    final source = File('${root.path}/native-${reply.length}');
    await source.writeAsBytes(bytes);
    reply.add({'name': name, 'path': source.path, 'size': bytes.length, 'problem': null});
  }

  setUp(() async {
    root = await Directory.systemTemp.createTemp('dsh-import-file-');
    reply = [];
    calls = [];
    forkCalls = 0;
    messenger.setMockMethodCallHandler(OhosAttachmentFiles.channel, (call) async {
      calls.add(call);
      if (call.method == 'pick') return reply;
      expect(call.method, 'release');
      return null;
    });
    messenger.setMockMethodCallHandler(forkChannel, (_) async {
      forkCalls++;
      return null;
    });
  });

  tearDown(() async {
    messenger.setMockMethodCallHandler(OhosAttachmentFiles.channel, null);
    messenger.setMockMethodCallHandler(forkChannel, null);
    await root.delete(recursive: true);
  });

  test('OHOS copies the picked file into the caller target and releases the batch', () async {
    await picked('官方素材包。.zip', [1, 2, 3, 4, 5]);
    final target = File('${root.path}/target.zip');

    final copied = await copyPickedImportFile(target: target, maxBytes: 400 * 1024 * 1024, ohos: true);

    expect(copied?.path, target.path);
    expect(await target.readAsBytes(), [1, 2, 3, 4, 5]);
    expect(forkCalls, 0, reason: 'OH imports must not ask the URI-returning fork');
    final args = calls.first.arguments as Map;
    expect(args['limit'], 1);
    expect(args['maxFileBytes'], 200 * 1024 * 1024, reason: 'AttachmentFileStore refuses a larger request');
    expect(args['maxTotalBytes'], 400 * 1024 * 1024);
    expect(args['maxImageBytes'], 20 * 1024 * 1024);
    expect(calls.where((call) => call.method == 'release').length, 1);
    expect((calls.last.arguments as Map)['owner'], (calls.first.arguments as Map)['owner']);
  });

  test('a cancelled pick writes nothing and reports nothing', () async {
    final target = File('${root.path}/target.zip');

    expect(await copyPickedImportFile(target: target, maxBytes: 1024, ohos: true), isNull);

    expect(await target.exists(), isFalse);
    expect(calls.where((call) => call.method == 'release').length, 1);
  });

  test('native rejections become tooLarge or unreadable and leave no half-written target', () async {
    final target = File('${root.path}/target.zip');

    reply.add({'name': 'huge.zip', 'path': null, 'size': 0, 'problem': 'file_too_large'});
    await expectLater(
      copyPickedImportFile(target: target, maxBytes: 1024, ohos: true),
      throwsA(
        isA<ImportFileException>()
            .having((error) => error.problem, 'problem', ImportFileProblem.tooLarge)
            .having((error) => error.nativeProblem, 'nativeProblem', 'file_too_large'),
      ),
    );
    expect(await target.exists(), isFalse);

    reply
      ..clear()
      ..add({'name': 'broken.zip', 'path': null, 'size': 0, 'problem': 'unreadable'});
    await expectLater(
      copyPickedImportFile(target: target, maxBytes: 1024, ohos: true),
      throwsA(isA<ImportFileException>().having((error) => error.problem, 'problem', ImportFileProblem.unreadable)),
    );
  });

  test('other platforms keep asking file_picker', () async {
    final target = File('${root.path}/target.zip');

    expect(await copyPickedImportFile(target: target, maxBytes: 1024, ohos: false), isNull);

    expect(forkCalls, 1);
    expect(calls, isEmpty);
  });
}